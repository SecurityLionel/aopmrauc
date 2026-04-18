#include "health.h"

// 全局变量
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static char currentDayFolder[16] = {0}; // 存储当前日期文件夹名

void *recordingHealthInfThread(void *para)
{
	int first_run = 1;
	bothHealthRecord_t record;

	updateDailyFolderName();

	while (1)
	{
		pthread_mutex_lock(&mutex);

		// 检查是否需要创建新的日期文件夹
		if (createDailyFolder() == 0)
		{
			// 读取温度
			gatherDeviceHealthInf(&record);
			
			if ((bothHealthRecord_t *)&record != NULL)
			{
				// 获取当前时间用于文件名
				char timeStr[15];
				char dateStr[15];
				getCurrentDatetime(dateStr, timeStr);
				
				// 构建文件路径
				char filepath[256];
				snprintf(filepath, sizeof(filepath), "%s/%s/%s.log", RECORD_PATH, currentDayFolder, timeStr);

				// 写入数据
				FILE *file = fopen(filepath, "w");
				if (file)
				{
					fprintf(file, "时间: %s ", timeStr);
					fprintf(file, "%s\n", dateStr);

					recordHealthInf(&record, file);

					fclose(file);

					if (first_run)
					{
						printf("已保存到: %s\n", filepath);
						first_run = 0;
					}
					else
					{
						printf("文件: %s\n", filepath);
					}
				}
				else
				{
					perror("创建记录文件失败");
				}
			}
			else
			{
				fprintf(stderr, "读取健康管理信息失败\n");
			}
		}

		pthread_mutex_unlock(&mutex);

		// 第一次运行后等待5分钟
		sleep(CHECK_INTERVAL);
	}

	return NULL;
}

/* @brief: 更新日期文件夹变量 */
void updateDailyFolderName(void)
{
	DIR *dir = opendir(RECORD_PATH);
	struct dirent *entry;
	unsigned char tempStr[16];
	int new = 0;

	if (!dir)
	{
		perror("无法打开记录目录");
		return;
	}

	memset(currentDayFolder, 0, 16 * sizeof(char));

	// 获取健康管理日志目录下最新的文件夹名
	while ((entry = readdir(dir)) != NULL)
	{
		if ((strlen(entry->d_name) == 8))
		{
			if (strncmp(currentDayFolder, entry->d_name, 8) < 0)
			{
				strncpy(currentDayFolder, entry->d_name, 8);
			}
		}
	}
}

int createDailyFolder(void)
{
	char dateStr[15];
	char timeStr[15];

	getCurrentDatetime(dateStr, timeStr);

	// 检查当天的日期文件夹是否存在
	if (strcmp(currentDayFolder, dateStr) != 0)
	{
		strcpy(currentDayFolder, dateStr);

		// 构建完整路径
		char foldePath[256];
		snprintf(foldePath, sizeof(foldePath), "%s/%s", RECORD_PATH, currentDayFolder);

		// 创建日期文件夹
		if (mkdir(foldePath, 0755) == -1)
		{
			perror("创建日期文件夹失败");
			return -1;
		}
		else
		{
			printf("创建新的日期文件夹: %s\n", foldePath);
		}
				

		// 清理30天前的旧文件夹
		cleanupOldFolders();
				
	}
				

	return 0;
}

void cleanupOldFolders(void)
{
	DIR *dir = opendir(RECORD_PATH);
	if (!dir)
	{
		perror("无法打开记录目录");
		return;
	}

	time_t now = time(NULL);
	struct tm *nowTme = localtime(&now);
	int currentYear = nowTme->tm_year + 1900;
	int currentMonth = nowTme->tm_mon + 1;
	int currentDate = nowTme->tm_mday;
	int dayInMonth = 0;
	int dayDiffs = 0;
	int year, month, day;

	struct dirent *entry;

	// 1. 遍历record目录下的文件夹
	while ((entry = readdir(dir)) != NULL)
	{
		// 2. 检查每个文件夹是否为8位数字名 (YYYYMMDD)
		if (strlen(entry->d_name) == 8)
		{
			int isValid = 1;
			for (int i = 0; i < 8; i++)
			{
				if (!isdigit(entry->d_name[i]))
				{
					isValid = 0;
					break;
				}
			}

			if (isValid)
			{
				// 3. 解析目录名中的日期
				char yearStr[5], monthStr[3], dayStr[3];
				strncpy(yearStr, entry->d_name, 4);
				yearStr[4] = '\0';
				strncpy(monthStr, entry->d_name + 4, 2);
				monthStr[2] = '\0';
				strncpy(dayStr, entry->d_name + 6, 2);
				dayStr[2] = '\0';

				// int folder_year = atoi(yearStr);
				// int folder_month = atoi(monthStr);
				// int folder_day = atoi(dayStr);

				// 4. 计算日期差异（考虑闰年）
				year = atoi(yearStr);
				month = atoi(monthStr);
				day = atoi(dayStr);

				while (year < currentYear || (year == currentYear && month < currentMonth) || (year == currentYear && month == currentMonth && day < currentDate))
				{
					day++;
					dayDiffs++;

					// 日志记录月份对应的天数
					dayInMonth = getDaysInMonth(year, month);
					if (day > dayInMonth)
					{
						day = 1;
						month++;

						if (month > MONTH_IN_YEAR)
						{
							month = 1;
							year++;
						}
					}

					if (dayDiffs > 30)
					{
						break;
					}
				}

				// 5. 删除30天之前的文件夹
				if (dayDiffs > 30)
				{
					dayDiffs = 0;
					char oldFoldePath[256];
					snprintf(oldFoldePath, sizeof(oldFoldePath), "%s/%s", RECORD_PATH, entry->d_name);

					// 递归删除目录
					char command[512];
					snprintf(command, sizeof(command), "rm -rf \"%s\"", oldFoldePath);
					int result = system(command);

					if (result == 0)
					{
						printf("已删除30天前的文件夹: %s\n", oldFoldePath);
					}
					else
					{
						fprintf(stderr, "删除文件夹失败: %s\n", oldFoldePath);
					}
				}
			}
		}
	}

	closedir(dir);
}

int isLeapYear(int year)
{
	return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int getDaysInMonth(int year, int month)
{
	switch (month)
	{
	case 1:
	case 3:
	case 5:
	case 7:
	case 8:
	case 10:
	case 12:
		return 31;
	case 4:
	case 6:
	case 9:
	case 11:
		return 30;
	case 2:
		return isLeapYear(year) ? 29 : 28;
	default:
		return 0;
	}
}

/* @brief: 获取当天时间。年月日，时分秒分别保存在两个变量中 */
void getCurrentDatetime(char *dateStr, char *timeStr)
{
	time_t now = time(NULL);
	struct tm *tmInfo = localtime(&now);

	// 生成日期字符串 (YYYYMMDD)
	strftime(dateStr, 15, "%Y%m%d", tmInfo);

	// 生成时间字符串 (HHMMSS)
	strftime(timeStr, 15, "%H%M%S", tmInfo);
}
