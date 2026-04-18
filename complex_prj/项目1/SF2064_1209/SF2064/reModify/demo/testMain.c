//#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

//extern struct rioidMap_s rioidMap[8];

void *dbTask(void)
{
    int dbVal = 0;

    do{
			sleep(1);
        printf("recv doorbell:%x\n", dbVal++);
    }while(1);
}

/****************************************** 测试函数 *******************************************/
void main(int argc, char **argv)
{
	pthread_t tid;
        pthread_create(&tid, NULL, dbTask, NULL);
        if(tid == 0){
            printf("pthread_create err\n");
            return ;
        }

        while(1){
        }
}
