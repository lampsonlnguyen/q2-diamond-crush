#include "tutorial.h"
int tutorial_begin(Tutorial *t,Session *s){
 if(t->stage!=TUTORIAL_OFF)return 0;
 Session practice;
 if(!session_start(&practice,0,42))return 0;
 t->previous=*s;*s=practice;t->stage=TUTORIAL_GUIDED;return 1;
}
void tutorial_record(Tutorial *t,int result){
 if(result==1&&(t->stage==TUTORIAL_GUIDED||t->stage==TUTORIAL_PRACTICE))t->stage++;
}
void tutorial_end(Tutorial *t,Session *s){
 if(t->stage==TUTORIAL_OFF)return;
 *s=t->previous;t->stage=TUTORIAL_OFF;
}
