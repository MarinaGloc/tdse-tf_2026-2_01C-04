#include "protocol.h"

#include <stdio.h>
#include <string.h>

static bool number(const char *text, uint32_t *value)
{
    uint32_t result=0u; if ((text==0)||(*text=='\0')) return false;
    while (*text!='\0') { if ((*text<'0')||(*text>'9')) return false; if(result>429496729u) return false; result=result*10u+(uint32_t)(*text-'0'); text++; }
    *value=result; return true;
}
static size_t reply(char *out,size_t cap,const char *format,uint32_t a,uint32_t b,uint32_t c,uint32_t d)
{ int n; if((out==0)||(cap==0u))return 0u; n=snprintf(out,cap,format,(unsigned long)a,(unsigned long)b,(unsigned long)c,(unsigned long)d); return n<0?0u:((size_t)n<cap?(size_t)n:cap-1u); }

size_t protocol_execute(const char *command, settings_t *settings, protocol_stats_t stats,
                        protocol_save_fn save, void *context, char *response, size_t capacity)
{
    uint32_t value; settings_t candidate;
    if ((command==0)||(settings==0)) return reply(response,capacity,"ERROR COMMAND",0,0,0,0);
    if (strcmp(command,"GET CONFIG")==0) return reply(response,capacity,"CONFIG TIMEOUT=%lu DIFFICULTY=%lu LIMIT=%lu",settings->response_timeout_ms,settings->difficulty,settings->reward_limit,0);
    if (strcmp(command,"GET STATS")==0) return reply(response,capacity,"STATS HITS=%lu ERRORS=%lu PORTIONS=%lu REJECTED=%lu",stats.hits,stats.errors,stats.portions,stats.rejected);
    if (strcmp(command,"SAVE")==0) return reply(response,capacity,(save!=0&&save(settings,context))?"OK":"ERROR FLASH",0,0,0,0);
    candidate=*settings;
    if (strncmp(command,"SET TIMEOUT ",12u)==0) { if(!number(command+12,&value)) goto range; candidate.response_timeout_ms=value; }
    else if (strncmp(command,"SET DIFFICULTY ",15u)==0) { if(!number(command+15,&value)||value>255u) goto range; candidate.difficulty=(uint8_t)value; }
    else if (strncmp(command,"SET LIMIT ",10u)==0) { if(!number(command+10,&value)||value>65535u) goto range; candidate.reward_limit=(uint16_t)value; }
    else return reply(response,capacity,"ERROR COMMAND",0,0,0,0);
    if (!settings_valid(&candidate)) goto range;
    *settings=candidate;
    return reply(response,capacity,"OK",0,0,0,0);
range: return reply(response,capacity,"ERROR RANGE",0,0,0,0);
}
