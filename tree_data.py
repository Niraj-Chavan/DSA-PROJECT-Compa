import matplotlib
matplotlib.use('Agg')  # Use non-interactive backend
import matplotlib.pyplot as plt
import networkx as nx
import json
from datetime import datetime

# Tree data structure for project analysis
class TreeNode:
    def __init__(self, name, node_type, value=None, description=""):
        self.name = name
        self.node_type = node_type  # 'root', 'branch', 'leaf'
        self.value = value
        self.description = description
        self.children = []
        self.parent = None
    
    def add_child(self, child_node):
        child_node.parent = self
        self.children.append(child_node)
    
    def to_dict(self):
        return {
            'name': self.name,
            'type': self.node_type,
            'value': self.value,
            'description': self.description,
            'children': [child.to_dict() for child in self.children]
        }

# Create comprehensive tree data for the project
def create_project_tree():
    # Root node
    root = TreeNode("DS_Actual_CP", "root", 100, "Main Project Root")
    
    # Level 1 - Major Components
    data_structures = TreeNode("Data Structures", "branch", 30, "Core data structure implementations")
    algorithms = TreeNode("Algorithms", "branch", 35, "Algorithm implementations and analysis")
    analysis = TreeNode("Analysis", "branch", 20, "Performance analysis and metrics")
    resources = TreeNode("Resources", "branch", 15, "Documentation and resources")
    
    root.add_child(data_structures)
    root.add_child(algorithms)
    root.add_child(analysis)
    root.add_child(resources)
    
    # Level 2 - Data Structures sub-components
    linear_ds = TreeNode("Linear DS", "branch", 15, "Linear data structures")
    tree_ds = TreeNode("Tree DS", "branch", 10, "Tree-based structures")
    graph_ds = TreeNode("Graph DS", "branch", 5, "Graph data structures")
    
    data_structures.add_child(linear_ds)
    data_structures.add_child(tree_ds)
    data_structures.add_child(graph_ds)
    
    # Level 3 - Linear Data Structures
    linked_list = TreeNode("Linked List", "leaf", 5, "Singly & Doubly linked lists")
    stack = TreeNode("Stack", "leaf", 3, "LIFO implementation")
    queue = TreeNode("Queue", "leaf", 3, "FIFO implementation")
    array = TreeNode("Dynamic Array", "leaf", 4, "Resizable array implementation")
    
    linear_ds.add_child(linked_list)
    linear_ds.add_child(stack)
    linear_ds.add_child(queue)
    linear_ds.add_child(array)
    
    # Level 3 - Tree Data Structures
    bst = TreeNode("Binary Search Tree", "leaf", 4, "BST with insert/delete/search")
    avl = TreeNode("AVL Tree", "leaf", 3, "Self-balancing BST")
    heap = TreeNode("Heap", "leaf", 3, "Min/Max heap implementation")
    
    tree_ds.add_child(bst)
    tree_ds.add_child(avl)
    tree_ds.add_child(heap)
    
    # Level 3 - Graph Data Structures
    adjacency = TreeNode("Adjacency List", "leaf", 2, "List representation")
    matrix = TreeNode("Adjacency Matrix", "leaf", 2, "Matrix representation")
    
    graph_ds.add_child(adjacency)
    graph_ds.add_child(matrix)
    
    # Level 2 - Algorithms sub-components
    sorting = TreeNode("Sorting", "branch", 15, "Sorting algorithms")
    searching = TreeNode("Searching", "branch", 10, "Search algorithms")
    graph_algo = TreeNode("Graph Algorithms", "branch", 10, "Graph traversal and analysis")
    
    algorithms.add_child(sorting)
    algorithms.add_child(searching)
    algorithms.add_child(graph_algo)
    
    # Level 3 - Sorting Algorithms
    quick = TreeNode("Quick Sort", "leaf", 5, "Divide & conquer sorting")
    merge = TreeNode("Merge Sort", "leaf", 5, "Stable sorting algorithm")
    bubble = TreeNode("Bubble Sort", "leaf", 2, "Simple comparison sort")
    insertion = TreeNode("Insertion Sort", "leaf", 2, "In-place sorting")
    
    sorting.add_child(quick)
    sorting.add_child(merge)
    sorting.add_child(bubble)
    sorting.add_child(insertion)
    
    # Level 3 - Searching Algorithms
    binary = TreeNode("Binary Search", "leaf", 5, "O(log n) search")
    dfs = TreeNode("DFS", "leaf", 5, "Depth-first search")
    bfs = TreeNode("BFS", "leaf", 5, "Breadth-first search")
    
    searching.add_child(binary)
    searching.add_child(dfs)
    searching.add_child(bfs)
    
    # Level 3 - Graph Algorithms
    dijkstra = TreeNode("Dijkstra", "leaf", 5, "Shortest path algorithm")
    kruskal = TreeNode("Kruskal", "leaf", 5, "Minimum spanning tree")
    prim = TreeNode("Prim", "leaf", 5, "MST algorithm")
    
    graph_algo.add_child(dijkstra)
    graph_algo.add_child(kruskal)
    graph_algo.add_child(prim)
    
    # Level 2 - Analysis sub-components
    complexity = TreeNode("Complexity", "branch", 10, "Time/Space complexity analysis")
    metrics = TreeNode("Metrics", "branch", 10, "Performance metrics")
    
    analysis.add_child(complexity)
    analysis.add_child(metrics)
    
    # Level 3 - Complexity
    time_complex = TreeNode("Time Complexity", "leaf", 5, "Big-O analysis")
    space_complex = TreeNode("Space Complexity", "leaf", 5, "Memory usage analysis")
    
    complexity.add_child(time_complex)
    complexity.add_child(space_complex)
    
    # Level 3 - Metrics
    runtime = TreeNode("Runtime", "leaf", 5, "Execution time measurements")
    memory = TreeNode("Memory", "leaf", 5, "Memory consumption tracking")
    
    metrics.add_child(runtime)
    metrics.add_child(memory)
    
    # Level 2 - Resources sub-components
    docs = TreeNode("Documentation", "leaf", 8, "Project documentation")
    tests = TreeNode("Tests", "leaf", 5, "Test cases and coverage")
    examples = TreeNode("Examples", "leaf", 2, "Usage examples")
    
    resources.add_child(docs)
    resources.add_child(tests)
    resources.add_child(examples)
    
    return root

def create_networkx_graph(tree_root):
    """Convert tree structure to NetworkX graph for visualization"""
    G = nx.DiGraph()
    
    def add_nodes_edges(node):
        G.add_node(node.name, type=node.node_type, value=node.value or 0, 
                   description=node.description)
        for child in node.children:
            G.add_edge(node.name, child.name)
            add_nodes_edges(child)
    
    add_nodes_edges(tree_root)
    return G

def visualize_tree(G, output_file="tree_visualization.png"):
    """Create and save tree visualization"""
    plt.figure(figsize=(20, 14))
    
    # Set up hierarchical layout
    pos = nx.spring_layout(G, k=2, iterations=50, seed=42)
    
    # Color mapping by node type
    color_map = {
        'root': '#FF6B6B',
        'branch': '#4ECDC4',
        'leaf': '#45B7D1'
    }
    
    node_colors = [color_map.get(G.nodes[node]['type'], '#95A5A6') for node in G.nodes()]
    
    # Node sizes based on value
    node_sizes = [G.nodes[node]['value'] * 300 for node in G.nodes()]
    
    # Draw the graph
    nx.draw_networkx_nodes(G, pos, node_color=node_colors, 
                          node_size=node_sizes, alpha=0.9)
    nx.draw_networkx_edges(G, pos, edge_color='#2C3E50', 
                          arrows=True, arrowsize=20, 
                          arrowstyle='-|>', width=2, alpha=0.6)
    nx.draw_networkx_labels(G, pos, font_size=8, font_weight='bold')
    
    plt.title("Project Tree Structure - DS_Actual_CP", 
             fontsize=16, fontweight='bold', pad=20)
    plt.axis('off')
    plt.tight_layout()
    plt.savefig(output_file, dpi=150, bbox_inches='tight')
    plt.close()
    
    return output_file

def print_tree_structure(node, prefix="", is_last=True):
    """Print tree structure in text format"""
    connector = "└── " if is_last else "├── "
    type_symbols = {'root': '●', 'branch': '■', 'leaf': '◆'}
    symbol = type_symbols.get(node.node_type, '○')
    
    value_str = f" (val: {node.value})" if node.value else ""
    print(f"{prefix}{connector}{symbol} {node.name}{value_str}")
    
    if node.children:
        extension = "    " if is_last else "│   "
        for i, child in enumerate(node.children):
            print_tree_structure(child, prefix + extension, i == len(node.children) - 1)

def generate_statistics(tree_root):
    """Generate statistics about the tree"""
    stats = {
        'total_nodes': 0,
        'root_nodes': 0,
        'branch_nodes': 0,
        'leaf_nodes': 0,
        'max_depth': 0,
        'total_value': 0
    }
    
    def traverse(node, depth=0):
        stats['total_nodes'] += 1
        stats['total_value'] += node.value or 0
        stats['max_depth'] = max(stats['max_depth'], depth)
        
        if node.node_type == 'root':
            stats['root_nodes'] += 1
        elif node.node_type == 'branch':
            stats['branch_nodes'] += 1
        elif node.node_type == 'leaf':
            stats['leaf_nodes'] += 1
        
        for child in node.children:
            traverse(child, depth + 1)
    
    traverse(tree_root)
    return stats

def export_to_json(tree_root, filename="tree_data.json"):
    """Export tree data to JSON file"""
    with open(filename, 'w') as f:
        json.dump(tree_root.to_dict(), f, indent=2)
    return filename

if __name__ == "__main__":
    # Create the tree
    print("=" * 60)
    print("TREE DATA STRUCTURE FOR DS_Actual_CP PROJECT")
    print("=" * 60)
    print()
    
    tree = create_project_tree()
    
    # Print tree structure
    print("TREE STRUCTURE:")
    print("-" * 40)
    print_tree_structure(tree)
    print()
    
    # Generate and print statistics
    stats = generate_statistics(tree)
    print("TREE STATISTICS:")
    print("-" * 40)
    print(f"Total Nodes: {stats['total_nodes']}")
    print(f"Root Nodes: {stats['root_nodes']}")
    print(f"Branch Nodes: {stats['branch_nodes']}")
    print(f"Leaf Nodes: {stats['leaf_nodes']}")
    print(f"Maximum Depth: {stats['max_depth']}")
    print(f"Total Value: {stats['total_value']}")
    print()
    
    # Create NetworkX graph
    G = create_networkx_graph(tree)
    
    # Visualize and save
    print("GENERATING VISUALIZATION...")
    output_file = visualize_tree(G)
    print(f"Visualization saved to: {output_file}")
    print()
    
    # Export to JSON
    json_file = export_to_json(tree)
    print(f"Tree data exported to: {json_file}")
    print()
    
    # Print graph info
    print("GRAPH INFORMATION:")
    print("-" * 40)
    print(f"Nodes: {G.number_of_nodes()}")
    print(f"Edges: {G.number_of_edges()}")
    print(f"Is Tree: {nx.is_tree(G)}")
    print(f"Is DAG: {nx.is_directed_acyclic_graph(G)}")
    print()
    
    # Print node details
    print("NODE DETAILS:")
    print("-" * 40)
    for node in G.nodes(data=True):
        print(f"  {node[0]:25} | Type: {node[1]['type']:8} | Value: {node[1]['value']}")
    print()
    
    print("=" * 60)
    print("TREE DATA GENERATION COMPLETE")
    print("=" * 60)