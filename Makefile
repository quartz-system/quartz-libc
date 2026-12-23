CC ?= cc
AR ?= ar
CFLAGS ?= -O2 -g
BUILD_DIR ?= build
PREFIX ?= /usr
COMPILER_INCLUDE = $(shell $(CC) -print-file-name=include)
MICA_CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -ffreestanding -fno-stack-protector -fPIE
COMPILE_C = $(CC) $(CPPFLAGS) -nostdinc -Iinclude -isystem "$(COMPILER_INCLUDE)" $(CFLAGS) $(MICA_CFLAGS) -c $< -o $@

.PHONY: all check install clean
all: $(BUILD_DIR)/crt1.o $(BUILD_DIR)/rcrt1.o $(BUILD_DIR)/libc.a

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/crt1.o: src/start-x86_64.S | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/rcrt1.o: src/start-pie-x86_64.S | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/exit.o: src/exit-x86_64.S | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/relocate.o: src/relocate-x86_64.c include/stdlib.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/start.o: src/start.c src/elf-x86_64.h include/stdio.h include/stdlib.h include/unistd.h include/errno.h include/string.h src/mapping-x86_64.h src/syscall-x86_64.h src/tls.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/string.o: src/string.c include/string.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/alloc.o: src/alloc-x86_64.c include/stdlib.h include/string.h include/errno.h src/mapping-x86_64.h src/syscall-x86_64.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/io.o: src/io-x86_64.c src/syscall-x86_64.h include/errno.h include/fcntl.h include/unistd.h include/sys/stat.h include/sys/types.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/strtoint.o: src/strtoint.c include/limits.h include/stdlib.h include/errno.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/clone.o: src/clone-x86_64.S | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/threads.o: src/threads-x86_64.c src/mapping-x86_64.h src/syscall-x86_64.h src/tls.h include/threads.h include/errno.h include/stdlib.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/stdio.o: src/stdio.c include/stdlib.h include/fcntl.h include/stdio.h include/errno.h include/string.h include/unistd.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/mutex.o: src/mutex.c src/syscall-x86_64.h include/pthread.h include/threads.h include/errno.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/mmap.o: src/mmap-x86_64.c src/syscall-x86_64.h include/errno.h include/sys/mman.h include/sys/types.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/libc.a: $(BUILD_DIR)/start.o $(BUILD_DIR)/string.o $(BUILD_DIR)/alloc.o $(BUILD_DIR)/io.o $(BUILD_DIR)/strtoint.o $(BUILD_DIR)/threads.o $(BUILD_DIR)/clone.o $(BUILD_DIR)/stdio.o $(BUILD_DIR)/exit.o $(BUILD_DIR)/relocate.o $(BUILD_DIR)/mutex.o $(BUILD_DIR)/mmap.o
	$(AR) rcs $@ $^

$(BUILD_DIR)/smoke.o: tests/smoke.c include/string.h include/stdlib.h include/unistd.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/smoke: $(BUILD_DIR)/crt1.o $(BUILD_DIR)/smoke.o $(BUILD_DIR)/libc.a
	$(CC) -nostdlib -static -no-pie -o $@ $^

$(BUILD_DIR)/allocation-test.o: tests/allocation.c include/sys/mman.h include/sys/types.h include/stdlib.h include/string.h include/errno.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/allocation-test: $(BUILD_DIR)/crt1.o $(BUILD_DIR)/allocation-test.o $(BUILD_DIR)/libc.a
	$(CC) -nostdlib -static -no-pie -o $@ $^

$(BUILD_DIR)/file-test.o: tests/file.c include/limits.h include/stdlib.h include/errno.h include/fcntl.h include/unistd.h include/sys/stat.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/file-test: $(BUILD_DIR)/crt1.o $(BUILD_DIR)/file-test.o $(BUILD_DIR)/libc.a
	$(CC) -nostdlib -static -no-pie -o $@ $^

$(BUILD_DIR)/threaded-file-test.o: tests/threaded-file.c include/limits.h include/stdio.h include/stdlib.h include/errno.h include/fcntl.h include/unistd.h include/pthread.h include/threads.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/threaded-file-test: $(BUILD_DIR)/crt1.o $(BUILD_DIR)/threaded-file-test.o $(BUILD_DIR)/libc.a
	$(CC) -nostdlib -static -no-pie -o $@ $^

$(BUILD_DIR)/stdio-test.o: tests/stdio.c include/stdio.h include/fcntl.h include/unistd.h include/errno.h include/string.h | $(BUILD_DIR)
	$(COMPILE_C)

$(BUILD_DIR)/stdio-test: $(BUILD_DIR)/crt1.o $(BUILD_DIR)/stdio-test.o $(BUILD_DIR)/libc.a
	$(CC) -nostdlib -static -no-pie -o $@ $^

$(BUILD_DIR)/threaded-file-pie: $(BUILD_DIR)/rcrt1.o $(BUILD_DIR)/threaded-file-test.o $(BUILD_DIR)/libc.a
	$(CC) -nostdlib -static-pie -Wl,-z,nopack-relative-relocs -o $@ $^

check: $(BUILD_DIR)/threaded-file-pie $(BUILD_DIR)/smoke $(BUILD_DIR)/allocation-test $(BUILD_DIR)/file-test $(BUILD_DIR)/threaded-file-test $(BUILD_DIR)/stdio-test
	@set -e; tmp=$$(mktemp -d); trap 'rm -rf -- "$$tmp"' EXIT; \
	    $(abspath $(BUILD_DIR))/stdio-test "$$tmp/output" > "$$tmp/output"; \
	    $(abspath $(BUILD_DIR))/stdio-test error >&-; \
	    (cd "$$tmp" && $(abspath $(BUILD_DIR))/stdio-test file)
	@set -e; tmp=$$(mktemp -d); trap 'rm -rf -- "$$tmp"' EXIT; \
	    printf '21\n' > "$$tmp/input"; printf '42\n' > "$$tmp/expected"; \
	    $(abspath $(BUILD_DIR))/threaded-file-test "$$tmp" > "$$tmp/output"; \
	    cmp "$$tmp/expected" "$$tmp/output"; \
	    $(abspath $(BUILD_DIR))/threaded-file-pie "$$tmp" > "$$tmp/output"; \
	    cmp "$$tmp/expected" "$$tmp/output"
	@tmp=$$(mktemp -d); trap 'rm -rf -- "$$tmp"' EXIT; \
	    $(abspath $(BUILD_DIR))/file-test "$$tmp/input"
	$(abspath $(BUILD_DIR))/allocation-test
	env -i MICA_TEST=present $(abspath $(BUILD_DIR))/smoke argument
	@status=0; env -i MICA_TEST=present $(abspath $(BUILD_DIR))/smoke exit || status=$$?; \
	    test "$$status" -eq 37

install: all
	install -d "$(DESTDIR)$(PREFIX)/include/sys" "$(DESTDIR)$(PREFIX)/lib"
	install -m 0644 include/*.h "$(DESTDIR)$(PREFIX)/include/"
	install -m 0644 include/sys/*.h "$(DESTDIR)$(PREFIX)/include/sys/"
	install -m 0644 "$(BUILD_DIR)/crt1.o" "$(BUILD_DIR)/rcrt1.o" "$(BUILD_DIR)/libc.a" "$(DESTDIR)$(PREFIX)/lib/"

clean:
	rm -rf -- $(BUILD_DIR)
