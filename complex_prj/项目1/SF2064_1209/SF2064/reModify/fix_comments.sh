#!/bin/bash
# 修复乱码注释的脚本

echo "开始修复乱码注释..."

# 修复Makefile中的中文注释
find . -name "Makefile*" -type f | while read file; do
    echo "处理: $file"
    # 修复常见的乱码模式
    sed -i 's/# ͱ־/# 编译器标志/g' "$file"
    sed -i 's/# Ŀļ/# 目标文件/g' "$file"
    sed -i 's/# ĬĿ꣺/# 默认目标：/g' "$file"
    sed -i 's/# ɿִļ/# 生成可执行文件/g' "$file"
    sed -i 's/# ԴļĿļ/# 编译源文件到目标文件/g' "$file"
    sed -i 's/# /# 清理/g' "$file"
done

# 修复C文件中的中文注释（可选）
find . -name "*.c" -type f | while read file; do
    echo "处理C文件: $file"
    # 这里可以添加更多的C文件修复规则
    sed -i 's/\/\/.*[^\x00-\x7F].*//g' "$file"  # 删除包含非ASCII字符的单行注释
    sed -i 's/\/\*.*[^\x00-\x7F].*\*\///g' "$file"  # 删除包含非ASCII字符的多行注释
done

echo "修复完成！"