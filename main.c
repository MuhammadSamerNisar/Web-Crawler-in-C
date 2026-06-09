#include "functions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <curl/curl.h>

void write_to_csv(const char* filename, int threadCount, int chunkSize, long timeTakenMs) {
   FILE* fp = fopen(filename, "a"); // "a" = append mode
   if (!fp) {
      perror("Failed to open CSV file");
      return;
   }

   // If file is empty, write the header
   fseek(fp, 0, SEEK_END);
   if (ftell(fp) == 0) {
      fprintf(fp, "threads,chunk_size,time_ms\n");
   }

   fprintf(fp, "%d,%d,%ld\n", threadCount, chunkSize, timeTakenMs);
   fclose(fp);
}

int main(int argc, char *argv[]) {
   if (argc != 4) {
      printf("Usage: %s <url_file_path> <num_threads> <chunk_size>\n", argv[0]);
      return 1;
   }

   char *file_path = argv[1];
   int num_threads = atoi(argv[2]);
   int chunk_size = atoi(argv[3]);

   if (num_threads <= 0 || num_threads > MAX_THREADS) {
      fprintf(stderr, "Error: Number of threads must be between 1 and %d\n", MAX_THREADS);
      return 1;
   }

   if (chunk_size < 0) {
      fprintf(stderr, "Error: Chunk size must be non-negative\n");
      return 1;
   }

   FILE *test_file = fopen(file_path, "r");
   if (!test_file) {
      fprintf(stderr, "Error: Cannot open file '%s'\n", file_path);
      perror("File error");
      return 1;
   }
   fclose(test_file);

   printf("===<<<<<< Multi-threaded Web Crawler >>>>>>===\n");
   printf("File path: %s\n", file_path);
   printf("Number of threads: %d\n", num_threads);
   printf("Chunk size: %d words%s\n", chunk_size, chunk_size == 0 ? " (auto-distribution)" : "");
   printf("=====================================\n\n");

   // Start timer
   struct timespec start_time, end_time;
   clock_gettime(CLOCK_MONOTONIC, &start_time);

   // Actual program logic
   curl_global_init(CURL_GLOBAL_DEFAULT);
   fetchBooks(file_path);
   initGlobalStats();
   printf("Processing books with %d threads and chunk size %d...\n", num_threads, chunk_size);
   processBooks(num_threads, chunk_size);
   printStatistics();
   freeBuffer();
   curl_global_cleanup();

   // End timer
   clock_gettime(CLOCK_MONOTONIC, &end_time);

   // Calculate duration in milliseconds
   long time_taken_ms = (end_time.tv_sec - start_time.tv_sec) * 1000 + (end_time.tv_nsec - start_time.tv_nsec) / 1000000;

   printf("\n=== Performance Statistics ===\n");
   printf("Total execution time: %.2f seconds\n", time_taken_ms / 1000.0);
   printf("Threads used: %d\n", num_threads);
   printf("Words per chunk: %d\n", chunk_size);
   printf("===============================\n");

   // Log to CSV
   write_to_csv("profiling_results.csv", num_threads, chunk_size, time_taken_ms);

   return 0;
}
