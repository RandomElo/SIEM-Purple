# Shared file, change it only with everyone's agreement.
# Every command runs in Docker: nothing to install besides Docker itself.

export HOST_UID := $(shell id -u)
export HOST_GID := $(shell id -g)

DEV := docker compose run --rm dev
LAB_NETWORK := siem-purple-lab
LAB_VOLUME := siem-purple-lab-logs
C_SOURCES = find src include tests -name '*.[ch]'

.PHONY: help build test lint format shell up down logs lab-shared lab-test clean

help: ## Show this help
	@grep -E '^[a-z-]+:.*## ' $(MAKEFILE_LIST) | awk -F':.*## ' '{printf "  make %-10s %s\n", $$1, $$2}'

build: ## Compile the backend (with ASan/UBSan)
	$(DEV) sh -c 'cmake -S . -B build && cmake --build build -j'

test: build ## Run every backend test
	$(DEV) ctest --test-dir build --output-on-failure

lint: build ## Check formatting and run clang-tidy
	$(DEV) sh -c "$(C_SOURCES) | xargs clang-format --dry-run --Werror"
	$(DEV) sh -c "find src -name '*.c' | xargs -r clang-tidy -p build --quiet"

format: ## Format the C code in place
	$(DEV) sh -c "$(C_SOURCES) | xargs clang-format -i"

shell: ## Open a shell in the dev container
	$(DEV) bash

up: lab-shared ## Start the SIEM (add --profile frontend once it exists)
	docker compose up --build -d

down: ## Stop the SIEM
	docker compose down

logs: ## Follow the SIEM logs
	docker compose logs -f

lab-shared: ## Create the network and volume shared with the lab
	@docker network inspect $(LAB_NETWORK) >/dev/null 2>&1 || docker network create --internal $(LAB_NETWORK)
	@docker volume inspect $(LAB_VOLUME) >/dev/null 2>&1 || docker volume create $(LAB_VOLUME)

lab-test: ## Run the lab unit tests (offline, in a Python container)
	docker run --rm -v "$(PWD):/repo" -w /repo/lab python:3.12-slim \
		python -m unittest discover -s . -p "test_*.py" -t .

clean: ## Remove the backend build directory
	$(DEV) sh -c 'rm -r build'
