# Cache Performance Analysis

A C++ benchmarking project that studies CPU cache behavior and the
performance impact of memory access patterns and false sharing.

## Objectives

- Compare sequential, strided and random memory access.
- Observe performance changes as the working set increases.
- Study the effect of cache locality.
- Demonstrate false sharing in multithreaded programs.
- Reduce false sharing using `alignas(64)`.

## Concepts

The project demonstrates:

- CPU cache hierarchy
- Cache lines
- Spatial locality
- Working sets
- Sequential access
- Strided access
- Random access
- Multithreading
- Atomic operations
- Cache coherence
- False sharing
- Cache-line alignment

## Implementation

Three memory access patterns are benchmarked:

### Sequential

```text
0 → 1 → 2 → 3 → 4 → ...
