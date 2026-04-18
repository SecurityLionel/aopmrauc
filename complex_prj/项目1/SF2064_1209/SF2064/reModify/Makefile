# 顶层Makefile - 重构后的项目结构
# 目录结构:
# - drv/        内核驱动
# - include/    暴露给应用层使用的接口/变量的头文件
# - lib/        生成的so库
# - src/        各模块源码
# - demo/       示例程序

.PHONY: all libs demo clean

all: libs demo

# 构建所有库
libs:
	@echo "构建V7库..."
	$(MAKE) -C lib/v7
	@echo "构建P2S库..."
	$(MAKE) -C lib/p2s
	@echo "构建Health库..."
	$(MAKE) -C lib/health
	@echo "构建FPGAProg库..."
	$(MAKE) -C lib/FPGAProg

# 构建示例程序
demo:
	@echo "构建示例程序..."
	$(MAKE) -C demo

# 清理所有
clean:
	@echo "清理库..."
	$(MAKE) -C lib/v7 clean
	$(MAKE) -C lib/p2s clean
	$(MAKE) -C lib/health clean
	$(MAKE) -C lib/FPGAProg clean
	@echo "清理示例程序..."
	$(MAKE) -C demo clean
	@echo "清理完成"

# 构建驱动（需要内核头文件）
drv:
	@echo "注意：构建驱动需要内核头文件"
	@echo "请在相应的内核环境中执行构建"

# 帮助信息
help:
	@echo "可用目标:"
	@echo "  all     - 构建所有库和示例程序（默认）"
	@echo "  libs    - 仅构建库"
	@echo "  demo    - 仅构建示例程序"
	@echo "  drv     - 构建驱动（需要内核环境）"
	@echo "  clean   - 清理所有构建文件"
	@echo "  help    - 显示此帮助信息"