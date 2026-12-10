#pragma once

#include <iostream>
#include <thread>
#include "CircularBuffer.h"
#include "WavReader.h"
#include "WavWriter.h"
#include "DSPFilter.h"

class Pipeline {
public:
    Pipeline(const std::string& inputPath, const std::string& outputPath,
              size_t chunkSize = 4096, size_t queueCapacity = 8)
        : reader_(inputPath),
          writer_(outputPath, reader_.sampleRate(), reader_.channels()),
          chunkSize_(chunkSize),
          readQueue_(queueCapacity),
          writeQueue_(queueCapacity) {}

    void run() {
        std::thread readerThread(&Pipeline::readLoop, this);
        std::thread writerThread(&Pipeline::writeLoop, this);
        std::thread filterThread(&Pipeline::filterLoop, this);

        readerThread.join();
        writerThread.join();
        filterThread.join();
    }

private:
    void readLoop() {
        bool done = false;
        while (!done) {
            AudioChunk chunk = reader_.readChunk(chunkSize_);
            chunk.readTime = std::chrono::steady_clock::now(); // for metrics
            done = chunk.is_last;
            readQueue_.push(std::move(chunk));
        }
        readQueue_.close();
    }
    
    void writeLoop() {
        AudioChunk chunk;
        double totalLatencyMs = 0.0;
        size_t count = 0;

        while (writeQueue_.pop(chunk)) {
            auto now = std::chrono::steady_clock::now();
            double latencyMs = std::chrono::duration<double, std::milli>(now - chunk.readTime).count();
            totalLatencyMs += latencyMs;
            count++;

            writer_.writeChunk(chunk);
        }

        if (count > 0) {
            std::cerr << "Average end-to-end latency: " << (totalLatencyMs / count) << " ms\n";
            std::cerr << "Chunks processed: " << count << "\n";
        }
    }

    void filterLoop() {
        AudioChunk chunk;
        while (readQueue_.pop(chunk)) {
            AudioChunk filtered = filter_.apply(chunk);
            bool wasLast = filtered.is_last;
            writeQueue_.push(std::move(filtered));
            if (wasLast) break;
        }
        writeQueue_.close();
    }

    WavReader reader_;
    WavWriter writer_;
    FIRLowPass filter_;
    size_t chunkSize_;
    CircularBuffer<AudioChunk> readQueue_;
    CircularBuffer<AudioChunk> writeQueue_;
};