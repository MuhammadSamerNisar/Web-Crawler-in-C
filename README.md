# 🕸️ Multi-threaded Web Crawler

This is a high-performance C program that uses multiple threads to download and process books (from URLs) concurrently. It leverages `libcurl` for HTTP requests and `pthreads` for parallelism. The program allows users to define the number of threads and chunk sizes for word processing, and it records execution time for performance profiling.

---

## 📦 Features

- Multi-threaded book downloading and parsing
- Word chunking and distribution
- Performance statistics and CSV-based profiling
- Configurable via command-line arguments
- Supports profiling using `gprof`

---

## ⚙️ Build Instructions

### ✅ Prerequisites

- **Compiler**: GCC
- **Libraries Required**:
  - `libcurl` — for fetching URLs
  - `pthread` — for multi-threading

---

### 🧱 Build & Run

Use the provided `Makefile`:

```bash
make            # Compile normally
./webcrawler urls.txt <num_threads> <chunk_size>
