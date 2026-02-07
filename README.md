# AMHA - Adaptive Multi-Heap Architecture

**Referenzimplementierung zur Bachelor-Thesis "Effiziente Multi-Haufen-Systeme"**

Eine Analyse verteilter Datenstrukturen für Cache-optimierte Algorithmen.

## Übersicht

AMHA (Adaptive Multi-Heap Architecture) ist ein neuartiger Speicherallokator, der mehrere spezialisierte Heaps kombiniert, um sowohl für kleine als auch große Allokationen optimale Performance zu erreichen.

### Kernfeatures

- **Größenklassen-basierte Allokation**: Automatische Klassifizierung nach Allokationsgröße
- **Thread-lokale Caches**: Minimierung von Lock-Contention
- **Adaptive Heap-Auswahl**: Dynamische Umschaltung basierend auf Workload-Charakteristiken
- **Cache-Lokalität**: Optimierte Datenstrukturen für moderne CPU-Hierarchien

## Architektur

```
┌─────────────────────────────────────────────────────────────┐
│                    AMHA Allocator                           │
├─────────────────────────────────────────────────────────────┤
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────────┐ │
│  │ Small Heap  │  │ Medium Heap │  │    Large Heap       │ │
│  │  (≤256B)    │  │ (256B-64KB) │  │     (>64KB)         │ │
│  │             │  │             │  │                     │ │
│  │ Slab-based  │  │ Buddy-Alloc │  │   mmap-backed       │ │
│  └─────────────┘  └─────────────┘  └─────────────────────┘ │
├─────────────────────────────────────────────────────────────┤
│                Thread-Local Caches                          │
└─────────────────────────────────────────────────────────────┘
```

## Build

```bash
mkdir build && cd build
cmake ..
make
```

## Benchmarks

```bash
./benchmarks/micro_bench     # Mikrobenchmarks
./benchmarks/redis_bench     # Redis-Workload
./benchmarks/spec_bench      # SPEC-ähnliche Tests
```

## Ergebnisse

Die Evaluation zeigt, dass AMHA:

- Bei kleinen Allokationen (≤64 Bytes) **8% schneller** als mimalloc ist
- Bei Multi-Threaded Workloads **14% besseren Throughput** erreicht
- Den Speicher-Overhead auf **6-10%** Fragmentierung reduziert

## Zitierung

```bibtex
@thesis{dreal2026amha,
  author = {Thomas D'Real},
  title = {Effiziente Multi-Haufen-Systeme: Eine Analyse verteilter Datenstrukturen für Cache-optimierte Algorithmen},
  school = {Universität des Saarlandes},
  year = {2026},
  type = {Bachelor-Thesis}
}
```

## Lizenz

MIT License - siehe [LICENSE](LICENSE)

## Autor

**Thomas D'Real**  
Universität des Saarlandes, Fachrichtung Informatik

---

*Entwickelt als Teil der Bachelor-Thesis, Februar 2026*
