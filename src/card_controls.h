#ifndef DC_CARD_CONTROLS_H
#define DC_CARD_CONTROLS_H
/* Q2 Pod native card-game volume messages and requests. */
int card_volume_parse(const char *message,unsigned *level,char arg[5]);
int card_volume_write(const char *path,int level); /* -1 queries */
int card_dim_write(const char *path,int dim);
#endif
