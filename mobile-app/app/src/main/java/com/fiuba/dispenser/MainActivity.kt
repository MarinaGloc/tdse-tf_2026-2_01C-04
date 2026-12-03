package com.fiuba.dispenser

import android.Manifest
import android.bluetooth.*
import android.bluetooth.le.*
import android.content.pm.PackageManager
import android.os.*
import android.widget.*
import androidx.appcompat.app.AppCompatActivity
import java.util.UUID

class MainActivity : AppCompatActivity() {
    private val serviceId=UUID.fromString("0000ffe0-0000-1000-8000-00805f9b34fb")
    private val charId=UUID.fromString("0000ffe1-0000-1000-8000-00805f9b34fb")
    private val devices=mutableListOf<BluetoothDevice>(); private lateinit var adapter:ArrayAdapter<String>
    private var gatt:BluetoothGatt?=null; private var characteristic:BluetoothGattCharacteristic?=null
    private lateinit var status:TextView; private lateinit var results:TextView
    private val received=StringBuilder()
    private val manager by lazy { getSystemService(BluetoothManager::class.java) }
    private val scanCallback=object:ScanCallback(){ override fun onScanResult(type:Int,r:ScanResult){ if(devices.none{it.address==r.device.address}){devices+=r.device;adapter.add("${r.device.name ?: "BLE"} · ${r.device.address}")} } }

    override fun onCreate(state:Bundle?) { super.onCreate(state); setContentView(R.layout.activity_main)
        status=findViewById(R.id.status); results=findViewById(R.id.results)
        adapter=ArrayAdapter(this,android.R.layout.simple_spinner_dropdown_item,mutableListOf()); findViewById<Spinner>(R.id.devices).adapter=adapter
        findViewById<Button>(R.id.scan).setOnClickListener { if(requestPermissionsIfNeeded()) scan() }
        findViewById<Button>(R.id.connect).setOnClickListener { devices.getOrNull(findViewById<Spinner>(R.id.devices).selectedItemPosition)?.let(::connect) }
        findViewById<Button>(R.id.config).setOnClickListener { send("GET CONFIG") }
        findViewById<Button>(R.id.stats).setOnClickListener { send("GET STATS") }
        findViewById<Button>(R.id.apply).setOnClickListener {
            val t=findViewById<EditText>(R.id.timeout).text.toString().toIntOrNull(); val d=findViewById<EditText>(R.id.difficulty).text.toString().toIntOrNull(); val l=findViewById<EditText>(R.id.limit).text.toString().toIntOrNull()
            if(t==null || t !in 1000..60000 || d==null || d !in 1..3 || l==null || l !in 1..100) Toast.makeText(this,"Revisá los valores",Toast.LENGTH_SHORT).show()
            else { send("SET TIMEOUT $t"); Handler(mainLooper).postDelayed({send("SET DIFFICULTY $d")},150); Handler(mainLooper).postDelayed({send("SET LIMIT $l")},300); Handler(mainLooper).postDelayed({send("SAVE")},450) }
        }
    }
    private fun requestPermissionsIfNeeded():Boolean { val p=if(Build.VERSION.SDK_INT>=31)arrayOf(Manifest.permission.BLUETOOTH_SCAN,Manifest.permission.BLUETOOTH_CONNECT) else arrayOf(Manifest.permission.ACCESS_FINE_LOCATION); val missing=p.filter{checkSelfPermission(it)!=PackageManager.PERMISSION_GRANTED}; if(missing.isNotEmpty()){requestPermissions(missing.toTypedArray(),7);return false}; return true }
    @Suppress("MissingPermission") private fun scan(){ devices.clear(); adapter.clear(); status.text="Buscando…"; manager.adapter.bluetoothLeScanner.startScan(scanCallback); Handler(mainLooper).postDelayed({manager.adapter.bluetoothLeScanner.stopScan(scanCallback);status.text="Seleccioná el HM-10"},5000) }
    @Suppress("MissingPermission") private fun connect(device:BluetoothDevice){ status.text="Conectando…"; gatt=device.connectGatt(this,false,callback) }
    private val callback=object:BluetoothGattCallback(){
        @Suppress("MissingPermission") override fun onConnectionStateChange(g:BluetoothGatt,s:Int,n:Int){ runOnUiThread{status.text=if(n==BluetoothProfile.STATE_CONNECTED)"Conectado" else "Desconectado"}; if(n==BluetoothProfile.STATE_CONNECTED)g.discoverServices() }
        @Suppress("MissingPermission") override fun onServicesDiscovered(g:BluetoothGatt,s:Int){ characteristic=g.getService(serviceId)?.getCharacteristic(charId); characteristic?.let { c -> g.setCharacteristicNotification(c,true); c.getDescriptor(UUID.fromString("00002902-0000-1000-8000-00805f9b34fb"))?.let { d -> d.value=BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE; g.writeDescriptor(d) } }; runOnUiThread{status.text=if(characteristic!=null)"HM-10 listo" else "FFE1 no encontrada"} }
        override fun onCharacteristicChanged(g:BluetoothGatt,c:BluetoothGattCharacteristic){ receive(c.value) }
        override fun onCharacteristicChanged(g:BluetoothGatt,c:BluetoothGattCharacteristic,value:ByteArray){ receive(value) }
    }
    @Suppress("MissingPermission") private fun send(text:String){ val c=characteristic ?: return Toast.makeText(this,"Primero conectá el HM-10",Toast.LENGTH_SHORT).show(); c.value=(text+"\n").toByteArray(); c.writeType=BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT; gatt?.writeCharacteristic(c) }
    @Synchronized private fun receive(bytes:ByteArray){ received.append(String(bytes,Charsets.UTF_8)); var end=received.indexOf("\n"); while(end>=0){ val line=received.substring(0,end).trim(); received.delete(0,end+1); if(line.isNotEmpty())show(line); end=received.indexOf("\n") } }
    private fun show(text:String)=runOnUiThread { status.text=text; if(text.startsWith("STATS ")) results.text=text.removePrefix("STATS ").replace(" ","\n"); if(text.startsWith("CONFIG ")) { Regex("TIMEOUT=(\\d+) DIFFICULTY=(\\d+) LIMIT=(\\d+)").find(text)?.destructured?.let{(t,d,l)->findViewById<EditText>(R.id.timeout).setText(t);findViewById<EditText>(R.id.difficulty).setText(d);findViewById<EditText>(R.id.limit).setText(l)} } }
    override fun onDestroy(){ super.onDestroy(); gatt?.close() }
}
