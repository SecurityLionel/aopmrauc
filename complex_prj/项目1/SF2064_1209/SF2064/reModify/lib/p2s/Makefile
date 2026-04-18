#CC = gcc
#OBJS = src/p2sFunc.o src/p2sDevInfo.o
#LIB = libp2sDll.a

#all : $(LIB)

#%.o : %.c
#	$(CC) -Iinclude -c $< -o $@ -pthread
	
#$(LIB) : $(OBJS)
#	rm -f $@
#	ar rc $@# $(OBJS)
#	rm -f $(OBJS)

#clean:
#	rm -f $(OBJS) $(LIB) 

# 编译器和标志
CC = gcc
CFLAGS = -Wall -Wextra -fPIC -I../../include
LDFLAGS = -shared -lpthread
TARGET = libp2s.so

# 源文件和目标文件
SRC_DIR = ../../src/p2s
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, %.o, $(SRCS))

# 默认目标：生成动态库
all: $(TARGET)

# 生成动态库
$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

# 编译源文件到目标文件
%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# 清理
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean


