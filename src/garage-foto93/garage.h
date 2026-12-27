#ifndef PHOTO_TEST
#include "verified.h"
#include "scanner.h"
#else
struct record {uint32_t id[4],item;};
#endif
struct vehicle {struct record car;};
struct garage {struct vehicle slots[32]; unsigned size;};
static struct garage garage;
static unsigned vehicle_index;
static int garage_pid;
static int add_vehicle(struct garage *g,const struct record *v){
    for(unsigned i=0;i<g->size;i++){
        struct record *old=&g->slots[i].car;
        if(!memcmp(old->id,v->id,sizeof v->id))return old->item==v->item;
    }
    if(g->size>=32)return 0;
    g->slots[g->size++].car=*v;
    return 1;
}
static const char *inventory(struct garage *g,int session){
#ifdef PHOTO_TEST
    (void)session;
    struct record a={{1,2,3,4},0x893F984Bu},b={{5,6,3,4},0x893F984Bu};
    if(!add_vehicle(g,&a)||!add_vehicle(g,&a)||!add_vehicle(g,&b)||g->size!=2)return "Mock";
#else
    static struct request r;
    static int attempted;
    if(attempted)return r.why?r.why:"Scan complete";
    attempted=1;
    r=(struct request){.pid=session,.query=1};
    inventory_worker(&r);
    if(!r.completed || r.why || r.err)return r.why?r.why:"Garage unavailable";
    for(unsigned i=0;i<4;i++){
        if(r.rows[i].count>8)return "Incomplete garage";
        for(unsigned j=0;j<r.rows[i].count;j++)
            if(!add_vehicle(g,&r.rows[i].records[j]))return "ID conflict";
    }
#endif
    return g->size?NULL:"Garage empty";
}
static void show_vehicle(void){
    static const struct {uint32_t item;const char *name;} catalog[]={
#include "items.inc"
    };
    if(!garage.size){phone_text(TXT_CAR,"Garage not loaded");return;}
    struct vehicle *v=&garage.slots[vehicle_index];
    const char *name="Vehicle";
    for(unsigned i=0;i<sizeof catalog/sizeof *catalog;i++)
        if(catalog[i].item==v->car.item){name=catalog[i].name;break;}
    char line[96];
    snprintf(line,sizeof line,"%u/%u %s %08X",vehicle_index+1,garage.size,name,v->car.id[3]);
    phone_text(TXT_CAR,line);
}
