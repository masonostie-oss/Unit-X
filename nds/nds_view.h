/* nds_view.h - the DSi camera, in its own file so tests/test_view.c can check it against the simulation.
   The sim looks along (sin yaw cos pitch, sin pitch, cos yaw cos pitch) with +x on the right, so at yaw 0 it faces +z.
   OpenGL and the DS look along -z, so z is mirrored; without that, forward and back are swapped on screen and
   drift from the controls as you turn. World units are drawn at 1/8 scale. Include after nds.h. */
#ifndef NDS_VIEW_H
#define NDS_VIEW_H
#include "ow_game.h"
static inline void nds_view(const ow_pilot *p){
    glRotateZ(p->roll*360/65536.0f);
    glRotateX(-((int16_t)p->pitch)*360/65536.0f); glRotateY(p->yaw*360/65536.0f);
    glScalef32(4096,4096,-4096);
    glTranslatef(-(p->pos.x/32768.0f),-((p->pos.y+(p->crouch?3686:6554))/32768.0f),-(p->pos.z/32768.0f));
}
#endif
