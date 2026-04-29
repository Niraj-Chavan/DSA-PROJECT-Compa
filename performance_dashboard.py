import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import networkx as nx
import json
import numpy as np

# Load metrics data
with open('dashboard/metrics.json', 'r') as f:
    metrics = json.load(f)

def create_performance_graph():
    """Create a performance analysis graph showing tree comparisons"""
    fig = plt.figure(figsize=(20, 15))
    
    # Color scheme
    colors = {
        'AVL': '#3b82f6',        # Blue
        'Red-Black': '#ef4444',  # Red
        'B-Tree': '#10b981',     # Green
        'B+ Tree': '#f59e0b'     # Yellow
    }
    
    # 1. Execution Time Comparison (Insert operation, Random, Size 10000)
    ax1 = plt.subplot(2, 3, 1)
    trees = ['AVL', 'Red-Black', 'B-Tree', 'B+ Tree']
    sizes = [1000, 10000, 100000]
    
    for size in sizes:
        times = []
        for tree in trees:
            # Find insert time for random data
            record = next((m for m in metrics 
                          if m['tree'] == tree 
                          and m['operation'] == 'Insert'
                          and m['dataset'] == 'Random'
                          and m['inputSize'] == size), None)
            times.append(record['executionTimeMs'] if record else 0)
        
        x_pos = np.arange(len(trees))
        width = 0.25
        ax1.bar(x_pos + (sizes.index(size) - 1) * width, times, width, 
               label=f'{size}', color=colors.values(), alpha=0.8)
    
    ax1.set_xlabel('Tree Type')
    ax1.set_ylabel('Execution Time (ms)')
    ax1.set_title('Insert Performance - Random Data')
    ax1.set_xticks(x_pos)
    ax1.set_xticklabels(trees)
    ax1.legend(title='Input Size')
    ax1.grid(True, alpha=0.3)
    
    # 2. Search Performance
    ax2 = plt.subplot(2, 3, 2)
    search_times = []
    for tree in trees:
        record = next((m for m in metrics 
                      if m['tree'] == tree 
                      and m['operation'] == 'Search'
                      and m['dataset'] == 'Random'
                      and m['inputSize'] == 10000), None)
        search_times.append(record['executionTimeMs'] if record else 0)
    
    bars = ax2.bar(trees, search_times, color=[colors[t] for t in trees])
    ax2.set_ylabel('Time (ms)')
    ax2.set_title('Search Performance (Size: 10K, Random)')
    ax2.grid(True, alpha=0.3, axis='y')
    
    # Add value labels on bars
    for bar, val in zip(bars, search_times):
        ax2.text(bar.get_x() + bar.get_width()/2., bar.get_height(),
                f'{val:.2f}', ha='center', va='bottom')
    
    # 3. Tree Height Comparison
    ax3 = plt.subplot(2, 3, 3)
    heights = []
    for tree in trees:
        record = next((m for m in metrics 
                      if m['tree'] == tree 
                      and m['operation'] == 'Insert'
                      and m['dataset'] == 'Random'
                      and m['inputSize'] == 10000), None)
        heights.append(record['maxHeight'] if record else 0)
    
    bars = ax3.bar(trees, heights, color=[colors[t] for t in trees])
    ax3.set_ylabel('Max Height')
    ax3.set_title('Tree Height (Size: 10K, Random)')
    ax3.grid(True, alpha=0.3, axis='y')
    
    for bar, val in zip(bars, heights):
        ax3.text(bar.get_x() + bar.get_width()/2., bar.get_height(),
                f'{val}', ha='center', va='bottom')
    
    # 4. Memory Usage
    ax4 = plt.subplot(2, 3, 4)
    memory = []
    for tree in trees:
        record = next((m for m in metrics 
                      if m['tree'] == tree 
                      and m['operation'] == 'Insert'
                      and m['dataset'] == 'Random'
                      and m['inputSize'] == 10000), None)
        memory.append(record['memoryBytes'] / 1024 if record else 0)  # KB
    
    bars = ax4.bar(trees, memory, color=[colors[t] for t in trees])
    ax4.set_ylabel('Memory (KB)')
    ax4.set_title('Memory Usage (Size: 10K, Random)')
    ax4.grid(True, alpha=0.3, axis='y')
    
    for bar, val in zip(bars, memory):
        ax4.text(bar.get_x() + bar.get_width()/2., bar.get_height(),
                f'{val:.1f}', ha='center', va='bottom')
    
    # 5. Range Query Performance
    ax5 = plt.subplot(2, 3, 5)
    range_times = []
    for tree in trees:
        record = next((m for m in metrics 
                      if m['tree'] == tree 
                      and m['operation'] == 'Range Query'
                      and m['dataset'] == 'Random'
                      and m['inputSize'] == 10000), None)
        range_times.append(record['executionTimeMs'] if record else 0)
    
    bars = ax5.bar(trees, range_times, color=[colors[t] for t in trees])
    ax5.set_ylabel('Time (ms)')
    ax5.set_title('Range Query Performance (Size: 10K)')
    ax5.grid(True, alpha=0.3, axis='y')
    
    for bar, val in zip(bars, range_times):
        ax5.text(bar.get_x() + bar.get_width()/2., bar.get_height(),
                f'{val:.3f}', ha='center', va='bottom')
    
    # 6. Dataset Impact on AVL Tree
    ax6 = plt.subplot(2, 3, 6)
    datasets = ['Random', 'Sorted', 'Reverse Sorted', 'Skewed']
    avl_times = []
    for ds in datasets:
        record = next((m for m in metrics 
                      if m['tree'] == 'AVL'
                      and m['operation'] == 'Insert'
                      and m['dataset'] == ds
                      and m['inputSize'] == 10000), None)
        avl_times.append(record['executionTimeMs'] if record else 0)
    
    bars = ax6.bar(datasets, avl_times, color=['#3b82f6', '#ef4444', '#f59e0b', '#8b5cf6'])
    ax6.set_ylabel('Time (ms)')
    ax6.set_title('AVL Tree - Insert Performance Across Datasets (Size: 10K)')
    ax6.tick_params(axis='x', rotation=45)
    ax6.grid(True, alpha=0.3, axis='y')
    
    for bar, val in zip(bars, avl_times):
        ax6.text(bar.get_x() + bar.get_width()/2., bar.get_height(),
                f'{val:.2f}', ha='center', va='bottom')
    
    plt.suptitle('Tree Data Structure Performance Analysis Dashboard', 
                 fontsize=16, fontweight='bold', y=0.995)
    plt.tight_layout()
    plt.savefig('dashboard/performance_graphs.png', dpi=150, bbox_inches='tight')
    plt.close()
    
    print("Performance graphs saved to dashboard/performance_graphs.png")

def create_tree_network_graph():
    """Create a network graph showing tree relationships"""
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(20, 10))
    sizes = [1000, 10000, 100000]
    colors = {
        'AVL': '#3b82f6',        # Blue
        'Red-Black': '#ef4444',  # Red
        'B-Tree': '#10b981',     # Green
        'B+ Tree': '#f59e0b'     # Yellow
    }
    
    # Create a tree structure graph
    G = nx.DiGraph()
    
    # Add nodes with attributes
    G.add_node("Balanced BSTs", type='category', size=3000)
    G.add_node("AVL", type='tree', size=2000)
    G.add_node("Red-Black", type='tree', size=2000)
    G.add_node("B-Trees", type='category', size=3000)
    G.add_node("B-Tree", type='tree', size=2000)
    G.add_node("B+ Tree", type='tree', size=2000)
    G.add_node("Operations", type='category', size=3000)
    G.add_node("Insert", type='op', size=1500)
    G.add_node("Search", type='op', size=1500)
    G.add_node("Delete", type='op', size=1500)
    G.add_node("RangeQuery", type='op', size=1500)
    
    # Add edges
    G.add_edge("Balanced BSTs", "AVL")
    G.add_edge("Balanced BSTs", "Red-Black")
    G.add_edge("B-Trees", "B-Tree")
    G.add_edge("B-Trees", "B+ Tree")
    G.add_edge("AVL", "Insert")
    G.add_edge("Red-Black", "Insert")
    G.add_edge("B-Tree", "Insert")
    G.add_edge("B+ Tree", "Insert")
    G.add_edge("AVL", "Search")
    G.add_edge("Red-Black", "Search")
    G.add_edge("B-Tree", "Search")
    G.add_edge("B+ Tree", "Search")
    G.add_edge("AVL", "Delete")
    G.add_edge("Red-Black", "Delete")
    G.add_edge("B-Tree", "Delete")
    G.add_edge("B+ Tree", "Delete")
    
    # Use hierarchical layout
    pos = nx.spring_layout(G, k=3, iterations=50, seed=42)
    
    # Color by node type
    color_map = {
        'category': '#FF6B6B',
        'tree': '#4ECDC4',
        'op': '#45B7D1'
    }
    
    node_colors = [color_map.get(G.nodes[node]['type'], '#95A5A6') for node in G.nodes()]
    node_sizes = [G.nodes[node]['size'] for node in G.nodes()]
    
    nx.draw_networkx_nodes(G, pos, node_color=node_colors, 
                          node_size=node_sizes, alpha=0.9, ax=ax1)
    nx.draw_networkx_edges(G, pos, edge_color='#2C3E50', 
                          arrows=True, arrowsize=20, 
                          arrowstyle='-|>', width=2, alpha=0.6, ax=ax1)
    nx.draw_networkx_labels(G, pos, font_size=10, font_weight='bold', ax=ax1)
    
    ax1.set_title("Tree Data Structure Relationships", fontsize=14, fontweight='bold')
    ax1.axis('off')
    
    # Create performance comparison chart
    ax2 = plt.subplot(1, 2, 2)
    
    # Get performance data for all trees
    tree_perf = {}
    for tree in ['AVL', 'Red-Black', 'B-Tree', 'B+ Tree']:
        insert_time = []
        for size in [1000, 10000, 100000]:
            record = next((m for m in metrics 
                          if m['tree'] == tree 
                          and m['operation'] == 'Insert'
                          and m['dataset'] == 'Random'
                          and m['inputSize'] == size), None)
            if record:
                insert_time.append(record['executionTimeMs'])
        tree_perf[tree] = insert_time
    
    # Create comparison chart
    x = np.arange(len(sizes))
    width = 0.2
    
    for i, (tree, times) in enumerate(tree_perf.items()):
        if times:
            ax2.bar(x + i * width, times, width, label=tree, color=colors[tree])
    
    ax2.set_xlabel('Input Size')
    ax2.set_ylabel('Execution Time (ms)')
    ax2.set_title('Insert Performance Scaling (Random Data)')
    ax2.set_xticks(x + width * 1.5)
    ax2.set_xticklabels(['1K', '10K', '100K'])
    ax2.legend()
    ax2.grid(True, alpha=0.3, axis='y')
    ax2.set_yscale('log')
    
    plt.suptitle('Tree Structure & Performance Analysis', fontsize=16, fontweight='bold')
    plt.tight_layout()
    plt.savefig('dashboard/tree_analysis_graph.png', dpi=150, bbox_inches='tight')
    plt.close()
    
    print("Tree analysis graph saved to dashboard/tree_analysis_graph.png")

if __name__ == "__main__":
    print("Generating performance analysis graphs...")
    create_performance_graph()
    create_tree_network_graph()
    print("\nAll performance graphs generated successfully!")