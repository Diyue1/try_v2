@echo off
chcp 65001 >nul
echo ========================================
echo    C语言编译器 Web前端启动脚本
echo ========================================
echo.

cd web

echo [1/3] 检查Node.js环境...
where node >nul 2>&1
if %errorlevel% neq 0 (
    echo ❌ 未检测到Node.js，请先安装Node.js
    echo 下载地址: https://nodejs.org/
    pause
    exit /b 1
)
echo ✅ Node.js已安装

echo.
echo [2/3] 检查依赖...
if not exist node_modules (
    echo 📦 首次运行，正在安装依赖...
    call npm install
    if %errorlevel% neq 0 (
        echo ❌ 依赖安装失败
        pause
        exit /b 1
    )
    echo ✅ 依赖安装完成
) else (
    echo ✅ 依赖已存在
)

echo.
echo [3/3] 启动服务器...
echo.
echo ========================================
echo  🚀 服务器启动中...
echo  📝 前端地址: http://localhost:3000/index.html
echo  ⚠️  按 Ctrl+C 停止服务器
echo ========================================
echo.

start http://localhost:3000/index.html
node server.js
