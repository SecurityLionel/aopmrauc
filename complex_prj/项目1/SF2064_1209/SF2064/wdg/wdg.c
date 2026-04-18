#include <fcntl.h>

void main(void)
{
	int fdWD;
	char chrTmp = 1;
	fdWD = open("/dev/watchdog",O_RDWR);    // 设备打开，看门狗出动
	if(fdWD < 0){
		printf("open /dev/watchdog failed\n");
		return ;
	}

	for(;;){
		write(fdWD, &chrTmp, 1);
		sleep(10);
	}

	close(fdWD);
}
