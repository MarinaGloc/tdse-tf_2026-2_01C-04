package com.fiuba.dispensador

import android.Manifest
import android.bluetooth.*
import android.bluetooth.le.*
import android.content.pm.PackageManager
import android.os.*
import android.widget.*
import androidx.appcompat.app.AppCompatActivity
import java.util.UUID

class ActividadPrincipal : AppCompatActivity() {
    private val uuidServicio = UUID.fromString("0000ffe0-0000-1000-8000-00805f9b34fb")
    private val uuidCaracteristica = UUID.fromString("0000ffe1-0000-1000-8000-00805f9b34fb")
    private val dispositivos = mutableListOf<BluetoothDevice>()
    private lateinit var adaptadorDispositivos: ArrayAdapter<String>
    private var conexion: BluetoothGatt? = null
    private var caracteristica: BluetoothGattCharacteristic? = null
    private lateinit var textoEstado: TextView
    private lateinit var resultadosEstadisticas: TextView
    private lateinit var resultadosSensores: TextView
    private val recibido = StringBuilder()
    private val pendientesEscritura = ArrayDeque<ByteArray>()
    private var escrituraEnCurso = false
    private val administradorBluetooth by lazy { getSystemService(BluetoothManager::class.java) }

    private val retornoBusqueda = object : ScanCallback() {
        override fun onScanResult(tipo: Int, resultado: ScanResult) {
            if (dispositivos.none { it.address == resultado.device.address }) {
                dispositivos += resultado.device
                adaptadorDispositivos.add("${resultado.device.name ?: "Dispositivo BLE"} · ${resultado.device.address}")
            }
        }
    }

    override fun onCreate(estadoGuardado: Bundle?) {
        super.onCreate(estadoGuardado)
        setContentView(R.layout.actividad_principal)
        textoEstado = findViewById(R.id.estado)
        resultadosEstadisticas = findViewById(R.id.resultados_estadisticas)
        resultadosSensores = findViewById(R.id.resultados_sensores)
        adaptadorDispositivos = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, mutableListOf())
        findViewById<Spinner>(R.id.dispositivos).adapter = adaptadorDispositivos

        findViewById<Button>(R.id.buscar).setOnClickListener {
            if (solicitarPermisosNecesarios()) buscarDispositivos()
        }
        findViewById<Button>(R.id.conectar).setOnClickListener {
            dispositivos.getOrNull(findViewById<Spinner>(R.id.dispositivos).selectedItemPosition)?.let(::conectar)
        }
        findViewById<Button>(R.id.leer_configuracion).setOnClickListener { enviar("OBTENER CONFIGURACION") }
        findViewById<Button>(R.id.actualizar_estadisticas).setOnClickListener { enviar("OBTENER ESTADISTICAS") }
        findViewById<Button>(R.id.actualizar_sensores).setOnClickListener { enviar("OBTENER SENSORES") }
        findViewById<Button>(R.id.aplicar).setOnClickListener { aplicarConfiguracion() }
    }

    private fun aplicarConfiguracion() {
        val tiempo = findViewById<EditText>(R.id.tiempo).text.toString().toIntOrNull()
        val dificultad = findViewById<EditText>(R.id.dificultad).text.toString().toIntOrNull()
        val limite = findViewById<EditText>(R.id.limite).text.toString().toIntOrNull()
        if (tiempo == null || tiempo !in 1000..60000 || dificultad == null || dificultad !in 1..3 ||
            limite == null || limite !in 1..100) {
            Toast.makeText(this, "Revisá los valores", Toast.LENGTH_SHORT).show()
            return
        }
        enviar("ESTABLECER TIEMPO $tiempo")
        enviar("ESTABLECER DIFICULTAD $dificultad")
        enviar("ESTABLECER LIMITE $limite")
        enviar("GUARDAR")
    }

    private fun solicitarPermisosNecesarios(): Boolean {
        val permisos = if (Build.VERSION.SDK_INT >= 31)
            arrayOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT)
        else arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)
        val faltantes = permisos.filter { checkSelfPermission(it) != PackageManager.PERMISSION_GRANTED }
        if (faltantes.isNotEmpty()) {
            requestPermissions(faltantes.toTypedArray(), 7)
            return false
        }
        return true
    }

    @Suppress("MissingPermission")
    private fun buscarDispositivos() {
        val explorador = administradorBluetooth.adapter?.bluetoothLeScanner
        if (explorador == null) {
            textoEstado.text = "Activá Bluetooth para buscar el HM-10"
            return
        }
        dispositivos.clear()
        adaptadorDispositivos.clear()
        textoEstado.text = "Buscando…"
        explorador.startScan(retornoBusqueda)
        Handler(mainLooper).postDelayed({
            administradorBluetooth.adapter?.bluetoothLeScanner?.stopScan(retornoBusqueda)
            textoEstado.text = "Seleccioná el HM-10"
        }, 5000)
    }

    @Suppress("MissingPermission")
    private fun conectar(dispositivo: BluetoothDevice) {
        textoEstado.text = "Conectando…"
        conexion = dispositivo.connectGatt(this, false, retornoConexion)
    }

    private val retornoConexion = object : BluetoothGattCallback() {
        @Suppress("MissingPermission")
        override fun onConnectionStateChange(gatt: BluetoothGatt, estado: Int, nuevoEstado: Int) {
            if (nuevoEstado != BluetoothProfile.STATE_CONNECTED) {
                synchronized(pendientesEscritura) {
                    pendientesEscritura.clear()
                    escrituraEnCurso = false
                }
                synchronized(recibido) { recibido.clear() }
                caracteristica = null
            }
            runOnUiThread {
                textoEstado.text = if (nuevoEstado == BluetoothProfile.STATE_CONNECTED) "Conectado" else "Desconectado"
            }
            if (nuevoEstado == BluetoothProfile.STATE_CONNECTED) gatt.discoverServices()
        }

        @Suppress("MissingPermission")
        override fun onServicesDiscovered(gatt: BluetoothGatt, estado: Int) {
            caracteristica = gatt.getService(uuidServicio)?.getCharacteristic(uuidCaracteristica)
            caracteristica?.let { encontrada ->
                gatt.setCharacteristicNotification(encontrada, true)
                encontrada.getDescriptor(UUID.fromString("00002902-0000-1000-8000-00805f9b34fb"))?.let { descriptor ->
                    descriptor.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                    gatt.writeDescriptor(descriptor)
                }
            }
            runOnUiThread { textoEstado.text = if (caracteristica != null) "HM-10 listo" else "FFE1 no encontrada" }
        }

        @Suppress("DEPRECATION")
        override fun onCharacteristicChanged(gatt: BluetoothGatt, encontrada: BluetoothGattCharacteristic) {
            recibir(encontrada.value)
        }

        override fun onCharacteristicChanged(gatt: BluetoothGatt, encontrada: BluetoothGattCharacteristic, valor: ByteArray) {
            recibir(valor)
        }

        override fun onCharacteristicWrite(gatt: BluetoothGatt, escrita: BluetoothGattCharacteristic, estado: Int) {
            synchronized(pendientesEscritura) {
                escrituraEnCurso = false
                if (estado == BluetoothGatt.GATT_SUCCESS) {
                    escribirSiguienteFragmento()
                } else {
                    pendientesEscritura.clear()
                    runOnUiThread { textoEstado.text = "Error al enviar por Bluetooth ($estado)" }
                }
            }
        }
    }

    @Suppress("MissingPermission", "DEPRECATION")
    private fun enviar(texto: String) {
        if (caracteristica == null || conexion == null) return Toast.makeText(
            this, "Primero conectá el HM-10", Toast.LENGTH_SHORT).show()
        val bytes = (texto + "\n").toByteArray(Charsets.UTF_8)
        synchronized(pendientesEscritura) {
            bytes.asList().chunked(20).forEach { fragmento ->
                pendientesEscritura.addLast(fragmento.toByteArray())
            }
            escribirSiguienteFragmento()
        }
    }

    @Suppress("MissingPermission", "DEPRECATION")
    private fun escribirSiguienteFragmento() {
        if (escrituraEnCurso || pendientesEscritura.isEmpty()) return
        val destino = caracteristica ?: return
        val gatt = conexion ?: return
        destino.value = pendientesEscritura.first()
        destino.writeType = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
        if (gatt.writeCharacteristic(destino)) {
            pendientesEscritura.removeFirst()
            escrituraEnCurso = true
        } else {
            pendientesEscritura.clear()
            runOnUiThread { textoEstado.text = "Bluetooth ocupado; intentá nuevamente" }
        }
    }

    @Synchronized
    private fun recibir(bytes: ByteArray) {
        recibido.append(String(bytes, Charsets.UTF_8))
        var fin = recibido.indexOf("\n")
        while (fin >= 0) {
            val linea = recibido.substring(0, fin).trim()
            recibido.delete(0, fin + 1)
            if (linea.isNotEmpty()) mostrar(linea)
            fin = recibido.indexOf("\n")
        }
    }

    private fun mostrar(texto: String) = runOnUiThread {
        textoEstado.text = texto
        if (texto.startsWith("ESTADISTICAS "))
            resultadosEstadisticas.text = texto.removePrefix("ESTADISTICAS ").replace(" ", "\n")
        if (texto.startsWith("SENSORES "))
            resultadosSensores.text = texto.removePrefix("SENSORES ").replace(" ", "\n")
        if (texto.startsWith("CONFIGURACION ")) {
            Regex("TIEMPO=(\\d+) DIFICULTAD=(\\d+) LIMITE=(\\d+)").find(texto)?.destructured?.let { (t, d, l) ->
                findViewById<EditText>(R.id.tiempo).setText(t)
                findViewById<EditText>(R.id.dificultad).setText(d)
                findViewById<EditText>(R.id.limite).setText(l)
            }
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        synchronized(pendientesEscritura) { pendientesEscritura.clear() }
        conexion?.close()
    }
}
