# GraphNet: Graph Algorithms and Network Analysis Toolkit

**Author:** Kevin Tieu  
**Personal project**

A pure-Python toolkit that implements core graph algorithms from first principles and provides a simple command-line analyzer. It demonstrates discrete mathematics concepts with concrete applications in routing, social networks, and dependency analysis. The command-line tool can be used by anyone who has Python installed; no specialized knowledge of the algorithms is required to run the examples.

## Requirements

- Python 3.8+
- `networkx` and `matplotlib` (optional, only needed for the visualization script)

## Installation

```bash
pip install -r requirements.txt
```

The core modules (`graph_core.py` and `algorithms.py`) have no external dependencies and can be imported directly.

## Quick Start (CLI)

The analyzer accepts a simple edge-list file (source target [weight]). A sample Humboldt County city network is included.

```bash
# Show connected components
python graph_analyzer.py examples/humboldt_cities.txt

# Degree centrality (which cities are most connected)
python graph_analyzer.py examples/humboldt_cities.txt --algorithm centrality

# Shortest path with Dijkstra (weights = approximate distances)
python graph_analyzer.py examples/humboldt_cities.txt --algorithm dijkstra --start Arcata --end Fortuna

# Unweighted path with BFS
python graph_analyzer.py examples/humboldt_cities.txt --algorithm bfs --start Arcata --end Fortuna
```

## Programmatic Use

```python
from graph_core import Graph
from algorithms import dijkstra_shortest_path, reconstruct_path

graph = Graph()
graph.add_edge("Arcata", "Eureka", 25)
graph.add_edge("Arcata", "McKinleyville", 8)
# ...

distances, parent = dijkstra_shortest_path(graph, "Arcata")
path = reconstruct_path(parent, "Arcata", "Eureka")
print(path, distances["Eureka"])
```

## Project Structure

| File / Directory       | Purpose                                      |
|------------------------|----------------------------------------------|
| `graph_core.py`        | Pure-Python graph (adjacency lists, weighted)|
| `algorithms.py`        | BFS, DFS, Dijkstra, centrality, components   |
| `graph_analyzer.py`    | Command-line network analysis tool           |
| `examples/`            | Sample edge lists and generated visualizations |
| `tests/`               | Basic correctness tests                      |
| `visualize_example.py` | Optional NetworkX/matplotlib visualization   |
| `requirements.txt`     | Optional dependencies                        |

## Algorithms and Real-World Applications

| Algorithm              | What it does                          | Everyday uses                                      |
|------------------------|---------------------------------------|----------------------------------------------------|
| BFS / DFS              | Traversal and reachability            | Social “people you may know”, maze solving, web crawling |
| Dijkstra               | Single-source shortest paths          | Navigation apps (Google Maps, ride-sharing)        |
| Degree centrality      | Ranking nodes by connections          | Influence measurement in social networks           |
| Connected components   | Finding clusters                      | Community detection, dependency grouping           |

These are the same families of algorithms that power route planners, friend-suggestion features, and recommendation graphs used by millions of people every day.

## Visualization

```bash
python visualize_example.py
```

This writes `examples/humboldt_cities_network.png` (requires the optional packages).

## Mathematical Foundations

- Breadth-first and depth-first search for traversal and connectivity.
- Dijkstra’s algorithm for non-negative weighted shortest paths.
- Degree centrality and simple ranking measures.
- Connected-components decomposition for cluster identification.

The implementations follow standard graph-theory results and are written for clarity rather than production-scale performance.
