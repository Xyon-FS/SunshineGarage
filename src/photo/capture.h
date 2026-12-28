#pragma once
#include <stdint.h>
void camera_prepare(int session);
void camera_reset(int game_changed);
void camera_tick(int selectable);
int camera_completed(void);
void camera_ack(void);
int camera_active(void);
int camera_returning(void);
int camera_import_started(void);
int camera_launch(int session,const uint32_t id[4],uint32_t item,const char *prior);
void camera_event(int ev);
const char *camera_result(void);
