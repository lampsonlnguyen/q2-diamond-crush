#ifndef DC_TUTORIAL_H
#define DC_TUTORIAL_H
#include "mode.h"
enum { TUTORIAL_OFF, TUTORIAL_GUIDED, TUTORIAL_PRACTICE, TUTORIAL_DONE };
typedef struct { Session previous; unsigned stage; } Tutorial;
int tutorial_begin(Tutorial *,Session *);
void tutorial_record(Tutorial *,int);
void tutorial_end(Tutorial *,Session *);
#endif
