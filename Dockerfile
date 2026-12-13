FROM ubuntu:22.04

RUN apt-get update && \
    apt-get install -y make gcc-arm-none-eabi

WORKDIR /workspace
COPY ./build.sh /workspace
ENTRYPOINT ["bash", "build.sh"]
