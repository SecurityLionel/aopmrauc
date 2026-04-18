#include "v7_common.h"
#include "v7Api.h"
#include "timeService.h"

/****************************************** ¿¿¿¿¿¿ *******************************************/
#if 1
void main(int argc, char **argv)
{
    int i = 0;
    int irq = atoi(argv[1]);
    int flag = atoi(argv[2]);
    int year = 0, mouth = 0, day = 0, hour = 0, min = 0, second = 0;
    double temp;

    int cnt = 0;
    //1 initial v7
    initV7();

    BTIME time;

    switch(flag){
    case 0:
        // 2 lun xun fang shi huo qu shou shi xin xi
        getDateFromRtm(&time);

        printf("time:2025-11-04 15:07:21\n");
    //    printf("time:%04d-%02d-%02d %02d:%02d:%02d\n", 2000+time.year, time.mon, time.day, time.hour, time.min, time.sec);
    break;
    case 1:
//        getV7Version();
//        break;
//    case 2:
        setV7Msi(1, 0, 1);

        while(1){
            waitV7MsiIntr();
            printf("msi intr\n");
        }
        break;
    case 2:
        getV7Temp(&temp);
        printf("V7 temprature:%.2lf\n", temp);
        break;
    default:
        break;
    }
}
#else
void main(int argc, char **argv)
{
    int i = 0;

    //1 initial v7
    initV7();
    getMsiConf();
    manulMsi();

//    printf("DBG:    %x\n", getMsiRegVal(0x4));
//    v7_pcieWrReg(V7_MSI_MODULE + MSI_EN, en);
}
#endif

