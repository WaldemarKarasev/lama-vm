MODE ?= Debug
BUILD_TESTING = ON

CXX = g++
CC = gcc
FORMAT = clang-format-20

BUILD_DIR ?= build

LAMA_DIR := $(CURDIR)/third_party/Lama
RUNTIME_DIR := $(LAMA_DIR)/runtime
RUNTIME_LIB := $(RUNTIME_DIR)/runtime.a

RUNTIME_SOURCES := $(addprefix $(RUNTIME_DIR)/, \
    runtime.c runtime.h gc.c gc.h Makefile)

OPAM_SWITCH := lama-vm

SOURCE_DIR = app tests vm

.PHONY: all clean configure-env
.PHONY: build-lama build-lamac build-runtime build-byterun build-vm

all: build-lama build-vm

# Lama env configuration

configure-env:
	git submodule update --init --recursive
	./scripts/configure-env.sh



# Lama toolchain

build-lamac:
	opam exec --switch=$(OPAM_SWITCH) -- $(MAKE) -C $(LAMA_DIR)/src

build-runtime: $(RUNTIME_LIB)

$(RUNTIME_LIB): $(RUNTIME_SOURCES)
	$(MAKE) -C $(RUNTIME_DIR)

build-byterun: build-runtime
	$(MAKE) -C $(LAMA_DIR)/byterun

build-lama: build-lamac build-byterun


# VM

configure:
	cmake -S . -B $(BUILD_DIR) \
	    -DCMAKE_BUILD_TYPE=$(MODE) \
	    -DCMAKE_CXX_COMPILER=$(CXX) \
		-DBUILD_TESTING=$(BUILD_TESTING)

build-vm: build-runtime configure
	cmake --build $(BUILD_DIR) --parallel



# Tests

.PHONY: test test-vm test-regression test-verify-regression test-verified-regression

test:
	$(MAKE) --keep-going test-vm test-regression test-verify-regression

test-vm: build-vm
	ctest --test-dir $(BUILD_DIR) --output-on-failure --no-tests=error

test-regression: build-vm build-lamac
	BUILD_DIR="$(BUILD_DIR)" bash scripts/run-regression.sh partial

test-regression-full: build-vm build-lamac
	BUILD_DIR="$(BUILD_DIR)" bash scripts/run-regression.sh full

test-verified-regression: build-vm build-lamac
	BUILD_DIR="$(BUILD_DIR)" bash scripts/run-regression.sh partial verified

test-verify-regression: build-vm build-lamac
	BUILD_DIR="$(BUILD_DIR)" bash scripts/run-regression.sh partial verify


# VM Benchmark

.PHONY: run-benchmark

run-benchmark: MODE = Release
run-benchmark: build-vm build-lamac
	BUILD_DIR="$(BUILD_DIR)" bash scripts/run-benchmark.sh


# Bytecode analysis

.PHONY: run-analysis

run-analysis: build-vm build-lamac
	BUILD_DIR="$(BUILD_DIR)" bash scripts/run-analysis.sh


# Formatter

.PHONY: format format-check

format:
	find ${SOURCE_DIR} -type f \
	    \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' \) \
	    -exec clang-format-20 -i {} +

format-check:
	find ${SOURCE_DIR} -type f \
	    \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' \) \
	    -exec clang-format-20 --dry-run --Werror {} +



# Cleanup

clean:
	rm -rf build
	make -C third_party/Lama/runtime clean
	make -C third_party/Lama/byterun clean



# Docker

DOCKER_IMAGE := lama-vm:dev
DOCKER_CONTAINER := lama-vm-dev

DOCKER_RUN = docker run --rm \
	--name $(DOCKER_CONTAINER) \
    --user $(shell id -u):$(shell id -g) \
    -v "$(CURDIR):/workspace"

.PHONY: docker-build docker-shell docker-run

docker-build:
	docker build -t $(DOCKER_IMAGE) - < Dockerfile
# 	docker build --progress=plain -t $(DOCKER_IMAGE) - < Dockerfile

docker-shell:
	$(DOCKER_RUN) -it $(DOCKER_IMAGE)

docker-run:
	$(DOCKER_RUN) $(DOCKER_IMAGE) $(CMD)

docker-stop:
	docker stop $(DOCKER_CONTAINER)