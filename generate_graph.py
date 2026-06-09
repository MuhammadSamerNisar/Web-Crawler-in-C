import matplotlib.pyplot as plt
import pandas as pd

# Load CSV
data = pd.read_csv('profiling_results.csv')

# Filter by chunk size (if needed)
chunk_size = 1000
filtered = data[data['chunk_size'] == chunk_size]

# Plot
plt.figure(figsize=(10, 6))
plt.plot(filtered['threads'], filtered['time_ms'], marker='o', linestyle='-', color='blue')
plt.title(f'Thread Count vs Completion Time (Chunk Size = {chunk_size})')
plt.xlabel('Thread Count')
plt.ylabel('Time (ms)')
plt.grid(True)
plt.xticks(filtered['threads'])  # Show exact thread values on X-axis
plt.tight_layout()
plt.savefig('thread_vs_time.png')
plt.show()
