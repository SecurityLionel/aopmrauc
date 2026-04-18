#include "ProgmaPro.h"
#include "p2sFunc.h"

void main(int argc, char *argv[])
{
    int channel = atoi(argv[1]);
    int  port   = atoi(argv[3]);
    char inf    = *argv[2];
    int val;

    initP2s();

    switch(inf)
    {
        case 's':
            val = rioSwiGetPortSpeed(channel, 0xff, 2, port);
            
            if(val == 0){
                printf("ERR@@@@@@@@@@@@@@@@@@@@@@@@ get port:%d spped err\n", port);
                break;
            }

            printf("port:%d speed:%d\n", port, val);
        break;
        case 'w':
            val = rioSwiGetPortWidth(channel, 0xff, 2, port);
            
            if(val == 0){
                printf("ERR@@@@@@@@@@@@@@@@@@@@@@@@ get port:%d spped err\n", port);
                break;
            }

            printf("port:%d width:%d\n", port, val);
        break;
        default:
        break;
    }
}
