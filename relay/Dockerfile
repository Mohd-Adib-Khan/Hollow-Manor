FROM python:3.12-slim
WORKDIR /app
COPY relay_server.py /app/relay_server.py
EXPOSE 54001/udp
ENV PORT=54001
CMD ["python3", "/app/relay_server.py"]
