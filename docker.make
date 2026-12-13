IMAGE := sas-build-firmwares
HOST_FW_DIR ?= /tmp/sas-firmwares
IMG_FW_DIR  := /firmwares
IMG_WD_DIR  := /workspace

build:
	docker build -t sas-build-firmwares .

run:
	mkdir -p ${HOST_FW_DIR}
	docker run -v "${HOST_FW_DIR}:${IMG_FW_DIR}" -v "$(shell pwd):${IMG_WD_DIR}" ${IMAGE}:latest
