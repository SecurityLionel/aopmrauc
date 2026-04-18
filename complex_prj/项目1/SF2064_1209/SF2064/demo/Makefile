#CC = gcc
#CFLAGS :=

#LY_ROOT = ./lib/
#LY_LIB_PATH = -L $(LY_ROOT)
#LY_LIB_NAME = -lrtmDll
#LY_INC = -I $(LY_ROOT)
#all:
#	$(CC) test.c $(LY_INC) $(LY_LIB_PATH) $(LY_LIB_NAME) -o test -lpthread

# 编译器和标志
CC = gcc
CFLAGS = -Wall -Wextra -I../lib/v7/include -I../lib/p2s/include -I../lib/health/include -O0
LDFLAGS = -L../lib/v7 -L../lib/p2s -L../lib/health -lV7 -lp2s -lHealth -Wl,-rpath=../lib/v7:../lib/p2s:../lib/health -lpthread

# 目标文件
TARGETS := example dbcnt health test fpgaCount v7 testMain
SRC =  example.c dbcnt.c health.c test.c fpgaCount.c v7_main.c testMain.c
OBJ = $(SRC:.c=.o)

# 默认目标：生成可执行文件
all: $(TARGETS)

# 生成可执行文件
$(TARGET): $(OBJ)
	$(CC) -o $@ $^ $(LDFLAGS)

# 编译源文件到目标文件
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# 清理
clean:
	rm -f $(OBJ) $(TARGETS)

.PHONY: all clean
