# 47DR Linux 应用程序 Makefile

CC = gcc
CFLAGS = -Wall -O2 -D_GNU_SOURCE -I. -I./rflib
LDFLAGS = -lm -lpthread

# 标准Linux构建配置

# 源文件列表 - 包含rflib源文件
SRCS = main.c hw_access.c init_47DR_PLL.c network.c uart.c sysmon.c control.c config.c \
       rflib/xrfdc.c rflib/xrfdc_g.c rflib/xrfdc_mts.c rflib/xrfdc_sinit.c rflib/mmap_io.c rflib/xrfdc_mixer.c

# Object files
OBJS = $(SRCS:.c=.o)

# 目标程序名
TARGET = 1_47DR_1G_8BIT_4CH_EXPPS_1_1

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Build completed: $(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	@echo "Clean completed"

# 显示编译信息
debug:
	@echo "Source files: $(SRCS)"
	@echo "Object files: $(OBJS)"
	@echo "Target: $(TARGET)"