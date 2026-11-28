#!/usr/bin/env python3
# -*- coding: utf-8 -*-

from flask import Flask, request, render_template, jsonify
import os
import socket
import threading

# 开源整理：默认仅本机访问；可信局域网联调时设置 TIANLIANG_BIND_HOST。
# 这是未完成鉴权与坐标合法性校验的实验原型，不应直接暴露到公网。
BIND_HOST = os.environ.get("TIANLIANG_BIND_HOST", "127.0.0.1")
app = Flask(__name__)

# 全局变量：保存 ESP8266 的 TCP 客户端 socket
tcp_client = None
tcp_server_thread = None
lock = threading.Lock()

# ================= TCP 服务器（接收 ESP8266 连接）=================
def tcp_server():
    global tcp_client
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((BIND_HOST, 3002))
    server.listen(1)
    print("[TCP] 服务器启动，监听端口 3002，等待 ESP8266 连接...")
    while True:
        try:
            client, addr = server.accept()
            print(f"[TCP] ESP8266 已连接: {addr}")
            with lock:
                tcp_client = client
            # 保持连接，直到客户端断开
            while True:
                data = client.recv(1024)
                if not data:
                    break
                # 可选：打印 ESP8266 发来的消息（如心跳）
                print(f"[TCP] 收到来自 ESP8266 的数据: {data.decode().strip()}")
            print(f"[TCP] ESP8266 断开连接: {addr}")
        except Exception as e:
            print(f"[TCP] 异常: {e}")
        finally:
            with lock:
                tcp_client = None
            try:
                client.close()
            except:
                pass

# TCP线程仅在直接运行本文件时启动，导入模块不会监听端口。

# ================= 网页路由 =================
@app.route('/')
def index():
    return render_template('index.html')

@app.route('/send', methods=['POST'])
def send_data():
    """网页通过 POST 发送数据，转发给 ESP8266"""
    global tcp_client
    data = request.get_json()
    if not data:
        return jsonify({'status': 'error', 'msg': 'Invalid JSON'}), 400

    num1 = data.get('num1')
    num2 = data.get('num2')
    if num1 is None or num2 is None:
        return jsonify({'status': 'error', 'msg': 'Missing num1 or num2'}), 400

    print(f"[HTTP] 收到网页数据: num1={num1}, num2={num2}")

    with lock:
        if tcp_client is None:
            return jsonify({'status': 'error', 'msg': 'ESP8266 not connected'}), 503
        try:
            payload = f"{num1},{num2}\n"
            tcp_client.send(payload.encode())
            print(f"[TCP] 已转发: {repr(payload)}")
            return jsonify({'status': 'ok', 'msg': 'forwarded'})
        except Exception as e:
            print(f"[TCP] 转发失败: {e}")
            return jsonify({'status': 'error', 'msg': str(e)}), 500

if __name__ == '__main__':
    threading.Thread(target=tcp_server, daemon=True).start()
    # HTTP和TCP共用绑定地址，默认仅本机；仅支持一个ESP8266客户端。
    app.run(host=BIND_HOST, port=3000, debug=False, threaded=True)
