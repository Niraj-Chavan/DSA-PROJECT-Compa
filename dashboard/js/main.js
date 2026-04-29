// ============================================================================
// Tree Performance Analysis Dashboard
// ============================================================================
// This module handles:
// - Loading/generating benchmark data for AVL, Red-Black, B-Tree, B+ Tree
// - Initializing Chart.js visualizations
// - Dynamic updates based on filter selections
// - Best performer calculations
// ============================================================================

console.log('[Dashboard] Starting Tree Performance Analysis Dashboard...');

// ============================================================================
// Configuration
// ============================================================================
const colors = {
    'AVL': '#3b82f6',
    'Red-Black': '#ef4444',
    'B-Tree': '#10b981',
    'B+ Tree': '#f59e0b'
};

const treeTypes = ['AVL', 'Red-Black', 'B-Tree', 'B+ Tree'];
const operations = ['Insert', 'Search', 'Delete', 'Range Query', 'Traversal'];
const datasetTypes = ['Random', 'Sorted', 'Reverse Sorted', 'Skewed', 'Real-world'];
const inputSizes = [1000, 10000, 100000];

let rawData = [];        // All benchmark data
let charts = {};         // Chart.js instances
let isDataLoaded = false; // Flag to track data loading

// ============================================================================
// Data Generation / Loading
// ============================================================================

/**
 * Generate realistic benchmark data for all tree types
 * Uses theoretical complexity models with realistic variations
 */
function generateBenchmarkData() {
    console.log('[Data] Generating simulated benchmark data...');
    const data = [];
    
    for (let size of inputSizes) {
        for (let dataset of datasetTypes) {
            for (let tree of treeTypes) {
                // Generate data for each operation
                for (let operation of operations) {
                    const record = generateSingleBenchmark(tree, dataset, size, operation);
                    if (record) {
                        data.push(record);
                    }
                }
            }
        }
    }
    
    console.log(`[Data] Generated ${data.length} benchmark records`);
    return data;
}

/**
 * Generate a single benchmark record with realistic values
 */
function generateSingleBenchmark(tree, dataset, size, operation) {
    // Base values vary by tree type (tuned for realistic performance)
    const baseFactors = {
        'AVL': { 
            insert: 0.8, search: 0.7, delete: 0.9, 
            memory: 24, height: 1.44, 
            rotFactor: 0.15  // rotation factor for inserts
        },
        'Red-Black': { 
            insert: 0.6, search: 0.65, delete: 0.8, 
            memory: 24, height: 2.0, 
            rotFactor: 0.08
        },
        'B-Tree': { 
            insert: 1.2, search: 1.0, delete: 1.3, 
            memory: 40, height: 1.0,
            splitFactor: 0.015
        },
        'B+ Tree': { 
            insert: 1.5, search: 1.1, delete: 1.6, 
            memory: 48, height: 1.0,
            splitFactor: 0.012
        }
    };
    
    const f = baseFactors[tree];
    
    // Calculate height based on tree type and size
    let height;
    if (tree === 'B-Tree' || tree === 'B+ Tree') {
        // B-trees have much smaller height due to higher branching factor
        height = Math.max(3, Math.floor(Math.log(size) / Math.log(200))) + 1;
    } else {
        // Binary trees: height ≈ c * log2(n)
        height = Math.ceil(f.height * Math.log2(size + 1));
    }
    
    // Dataset multipliers (affect execution time)
    const datasetMultipliers = {
        'AVL': { 'Random': 1.0, 'Sorted': 2.8, 'Reverse Sorted': 2.8, 'Skewed': 1.3, 'Real-world': 0.9 },
        'Red-Black': { 'Random': 1.0, 'Sorted': 1.15, 'Reverse Sorted': 1.15, 'Skewed': 1.08, 'Real-world': 0.95 },
        'B-Tree': { 'Random': 1.0, 'Sorted': 0.85, 'Reverse Sorted': 0.85, 'Skewed': 0.92, 'Real-world': 0.82 },
        'B+ Tree': { 'Random': 1.0, 'Sorted': 0.82, 'Reverse Sorted': 0.82, 'Skewed': 0.9, 'Real-world': 0.78 }
    };
    
    const datasetMult = datasetMultipliers[tree][dataset] || 1.0;
    
    // Size scaling factor (logarithmic complexity)
    // For search operations: O(log n)
    // For insert/delete: O(log n) comparisons + structural ops
    let sizeFactor;
    if (operation === 'Search') {
        sizeFactor = Math.log2(size) / 10;  // Normalized for realistic ms values
    } else if (operation === 'Traversal') {
        sizeFactor = (size / 10000) * Math.log2(size) / 5;
    } else if (operation === 'Range Query') {
        sizeFactor = Math.log2(size) / 15;
    } else {
        // Insert/Delete: log n + potential structural changes
        sizeFactor = (Math.log2(size) / 8) * (1 + Math.log2(size) / 50);
    }
    
    // Calculate base execution time (in milliseconds)
    let baseTime;
    switch(operation) {
        case 'Insert':
            // Insert: search position + potential rebalancing
            baseTime = f.insert * sizeFactor * datasetMult * 0.8;
            break;
        case 'Search':
            // Search: pure O(log n)
            baseTime = f.search * sizeFactor * datasetMult;
            break;
        case 'Delete':
            // Delete: search + potential rebalancing
            baseTime = f.delete * sizeFactor * datasetMult * 0.9;
            break;
        case 'Range Query':
            // Range query: depends on range size (fixed fraction here)
            baseTime = f.search * sizeFactor * datasetMult * 0.15;
            break;
        case 'Traversal':
            // Full tree traversal: O(n)
            baseTime = f.search * (size / 50000) * datasetMult * 0.3;
            break;
        default:
            baseTime = 0.1;
    }
    
    // Add realistic noise (±20%)
    const noise = 0.9 + Math.random() * 0.2;
    const executionTimeMs = Math.max(0.001, baseTime * noise);
    
    // Calculate comparisons (roughly proportional to height or size)
    let comparisons;
    if (operation === 'Traversal') {
        comparisons = 0;  // Not typically counted during traversal
    } else if (operation === 'Range Query') {
        comparisons = Math.floor((size * 0.008 + height * 2) * (1 + Math.random() * 0.2));
    } else {
        // Each operation roughly does O(height) comparisons
        comparisons = Math.floor(height * (1 + Math.random() * 0.3) * (size / 1000));
    }
    
    // Calculate structural operations (rotations, splits, recolorings)
    let singleRotations = 0, doubleRotations = 0, recolorings = 0, splits = 0;
    
    if (operation === 'Insert') {
        if (tree === 'AVL') {
            // AVL: more rotations to maintain strict balance
            const rotProb = f.rotFactor * (dataset === 'Sorted' ? 2.5 : 1);
            singleRotations = Math.floor(size * rotProb * (0.8 + Math.random() * 0.4));
            doubleRotations = Math.floor(singleRotations * 0.15);
        } else if (tree === 'Red-Black') {
            // Red-Black: fewer rotations, more recolorings
            singleRotations = Math.floor(size * f.rotFactor * (0.6 + Math.random() * 0.3));
            recolorings = Math.floor(size * 0.25 * (1 + Math.random() * 0.3));
        } else if (tree === 'B-Tree') {
            // B-Tree: splits are expensive but rare
            splits = Math.floor(size * f.splitFactor * (0.8 + Math.random() * 0.4));
        } else if (tree === 'B+ Tree') {
            // B+ Tree: similar to B-Tree
            splits = Math.floor(size * f.splitFactor * (0.7 + Math.random() * 0.3));
        }
    }
    
    // Memory calculation (bytes)
    // Each node stores key + pointers + metadata
    const memoryBytes = Math.floor(size * f.memory * (0.9 + Math.random() * 0.2));
    
    // Special operation times
    const rangeQueryTimeMs = operation === 'Range Query' ? executionTimeMs : 0;
    const traversalTimeMs = operation === 'Traversal' ? executionTimeMs : 0;
    
    return {
        tree,
        operation,
        dataset,
        inputSize: size,
        executionTimeMs: Math.round(executionTimeMs * 1000000) / 1000000,
        maxHeight: height,
        memoryBytes,
        comparisons,
        singleRotations,
        doubleRotations,
        recolorings,
        splits,
        rangeQueryTimeMs: Math.round(rangeQueryTimeMs * 1000000) / 1000000,
        traversalTimeMs: Math.round(traversalTimeMs * 1000000) / 1000000
    };
}

/**
 * Try to load metrics.json, fall back to generated data
 */
async function loadData() {
    console.log('[Data] Attempting to load metrics.json...');
    
    try {
        const response = await fetch('metrics.json');
        if (!response.ok) {
            throw new Error(`HTTP ${response.status}`);
        }
        const jsonData = await response.json();
        
        if (jsonData && Array.isArray(jsonData) && jsonData.length > 0) {
            console.log(`[Data] Successfully loaded ${jsonData.length} records from metrics.json`);
            rawData = jsonData;
            isDataLoaded = true;
            return true;
        }
    } catch (err) {
        console.warn('[Data] Failed to load metrics.json:', err.message);
        console.log('[Data] Falling back to simulated data generation...');
    }
    
    // Fallback to generated data
    rawData = generateBenchmarkData();
    isDataLoaded = true;
    console.log('[Data] Using simulated benchmark data');
    return true;
}

// ============================================================================
// Chart Management
// ============================================================================

/**
 * Create or update a Chart.js chart
 */
function buildChart(id, type, ctx, data, yTitle) {
    // Destroy existing chart if it exists
    if (charts[id]) {
        charts[id].destroy();
    }
    
    // Set global Chart.js defaults
    Chart.defaults.color = '#94a3b8';
    Chart.defaults.borderColor = '#475569';
    Chart.defaults.font.family = 'Inter, sans-serif';
    
    // Create new chart
    charts[id] = new Chart(ctx, {
        type: type,
        data: data,
        options: {
            responsive: true,
            maintainAspectRatio: false,
            interaction: {
                intersect: false,
                mode: 'index'
            },
            scales: {
                x: {
                    grid: { 
                        color: type === 'line' ? 'rgba(51, 65, 85, 0.5)' : 'transparent',
                        drawBorder: false
                    },
                    ticks: {
                        color: '#94a3b8'
                    }
                },
                y: {
                    title: { 
                        display: true, 
                        text: yTitle,
                        color: '#94a3b8',
                        font: {
                            size: 12,
                            weight: 'bold'
                        }
                    },
                    grid: { 
                        color: 'rgba(51, 65, 85, 0.5)',
                        drawBorder: false
                    },
                    ticks: {
                        color: '#94a3b8'
                    },
                    beginAtZero: true
                }
            },
            plugins: {
                legend: {
                    display: type === 'line' || data.datasets.length > 1,
                    labels: {
                        color: '#94a3b8',
                        usePointStyle: true,
                        padding: 20
                    }
                },
                tooltip: {
                    backgroundColor: 'rgba(15, 23, 42, 0.95)',
                    titleColor: '#f8fafc',
                    bodyColor: '#94a3b8',
                    borderColor: '#475569',
                    borderWidth: 1,
                    padding: 12,
                    cornerRadius: 8,
                    callbacks: {
                        label: function(context) {
                            let label = context.dataset.label || '';
                            if (label) {
                                label += ': ';
                            }
                            if (context.parsed !== null) {
                                let value = context.parsed.y || context.parsed;
                                if (yTitle.includes('Time')) {
                                    label += value.toFixed(3) + ' ms';
                                } else if (yTitle.includes('Memory')) {
                                    label += value.toLocaleString() + ' B';
                                } else {
                                    label += value.toLocaleString();
                                }
                            }
                            return label;
                        }
                    }
                }
            },
            animation: {
                duration: 300,
                easing: 'easeOutQuart'
            }
        }
    });
    
    console.log(`[Chart] Updated chart '${id}' (${type}) with ${data.datasets.length} datasets`);
}

// ============================================================================
// Dashboard Update Logic
// ============================================================================

/**
 * Main update function - called when any filter changes
 */
function updateDashboard() {
    if (!isDataLoaded) {
        console.warn('[Dashboard] Data not loaded yet, skipping update');
        return;
    }
    
    const operation = document.getElementById('operationSelect').value;
    const dataset = document.getElementById('datasetSelect').value;
    const size = parseInt(document.getElementById('sizeSelect').value);
    
    console.log('[Dashboard] Updating dashboard:', { operation, dataset, size });
    
    // Filter data for time-vs-size charts (same operation & dataset, all sizes)
    const sizeData = rawData.filter(d => 
        d.operation === operation && d.dataset === dataset
    );
    
    // Filter data for current specific selection (operation, dataset, size)
    const currentData = sizeData.filter(d => d.inputSize === size);
    
    console.log(`[Dashboard] sizeData: ${sizeData.length} records, currentData: ${currentData.length} records`);
    
    // Update all charts
    updateAllCharts(sizeData, currentData, operation);
    
    // Update data table
    populateTable(currentData);
    
    // Update best performers (only once on load)
    if (!window.bestPerformersCalculated) {
        calculateBestPerformersOverall();
        window.bestPerformersCalculated = true;
    }
}

/**
 * Update all charts with new data
 */
function updateAllCharts(sizeData, currentData, operation) {
    const trees = treeTypes;
    const sizes = inputSizes;
    
    // 1. Execution Time vs Input Size (Line Chart)
    updateTimeChart(sizeData, trees, sizes);
    
    // 2. Structural Operations (Rotations/Splits/Recolorings) - Bar Chart
    updateRotationsChart(currentData, trees);
    
    // 3. Tree Height Growth (Line Chart)
    updateHeightChart(sizeData, trees, sizes);
    
    // 4. Key Comparisons - Bar Chart
    updateComparisonsChart(currentData, trees);
    
    // 5. Memory Usage - Bar Chart  
    updateMemoryChart(currentData, trees);
    
    // 6. Traversal Time - Bar Chart
    updateTraversalChart(currentData, trees);
    
    // 7. Range Query Time - Bar Chart
    updateRangeQueryChart(currentData, trees);
}

/**
 * Update Execution Time vs Input Size chart
 */
function updateTimeChart(sizeData, trees, sizes) {
    const ctx = document.getElementById('timeChart').getContext('2d');
    
    const data = {
        labels: sizes,
        datasets: trees.map(tree => {
            const treeColor = colors[tree];
            return {
                label: tree,
                data: sizes.map(s => {
                    const record = sizeData.find(d => d.tree === tree && d.inputSize === s);
                    return record ? record.executionTimeMs : 0;
                }),
                borderColor: treeColor,
                backgroundColor: treeColor + '40',
                tension: 0.3,
                fill: false,
                pointBackgroundColor: treeColor,
                pointBorderColor: '#1e293b',
                pointBorderWidth: 2,
                pointRadius: 5,
                pointHoverRadius: 7
            };
        })
    };
    
    buildChart('time', 'line', ctx, data, 'Time (ms)');
}

/**
 * Update Rotations/Splits/Recolorings chart
 */
function updateRotationsChart(currentData, trees) {
    const ctx = document.getElementById('rotationsChart').getContext('2d');
    
    const data = {
        labels: trees,
        datasets: [{
            label: 'Structural Operations',
            data: trees.map(tree => {
                const record = currentData.find(d => d.tree === tree);
                if (!record) return 0;
                return record.singleRotations + 
                       record.doubleRotations * 2 + 
                       record.recolorings + 
                       record.splits;
            }),
            backgroundColor: trees.map(t => colors[t]),
            borderColor: trees.map(t => colors[t] + '80'),
            borderWidth: 1
        }]
    };
    
    buildChart('rotations', 'bar', ctx, data, 'Count');
}

/**
 * Update Tree Height chart
 */
function updateHeightChart(sizeData, trees, sizes) {
    const ctx = document.getElementById('heightChart').getContext('2d');
    
    const data = {
        labels: sizes,
        datasets: trees.map(tree => {
            const treeColor = colors[tree];
            return {
                label: tree,
                data: sizes.map(s => {
                    const record = sizeData.find(d => d.tree === tree && d.inputSize === s);
                    return record ? record.maxHeight : 0;
                }),
                borderColor: treeColor,
                backgroundColor: treeColor + '40',
                tension: 0.3,
                fill: false,
                pointBackgroundColor: treeColor,
                pointBorderColor: '#1e293b',
                pointBorderWidth: 2,
                pointRadius: 5,
                pointHoverRadius: 7
            };
        })
    };
    
    buildChart('height', 'line', ctx, data, 'Max Depth');
}

/**
 * Update Key Comparisons chart
 */
function updateComparisonsChart(currentData, trees) {
    const ctx = document.getElementById('comparisonsChart').getContext('2d');
    
    const data = {
        labels: trees,
        datasets: [{
            label: 'Key Comparisons',
            data: trees.map(tree => {
                const record = currentData.find(d => d.tree === tree);
                return record ? record.comparisons : 0;
            }),
            backgroundColor: trees.map(t => colors[t]),
            borderColor: trees.map(t => colors[t] + '80'),
            borderWidth: 1
        }]
    };
    
    buildChart('comparisons', 'bar', ctx, data, 'Count');
}

/**
 * Update Memory Usage chart
 */
function updateMemoryChart(currentData, trees) {
    const ctx = document.getElementById('memoryChart').getContext('2d');
    
    const data = {
        labels: trees,
        datasets: [{
            label: 'Memory Usage',
            data: trees.map(tree => {
                const record = currentData.find(d => d.tree === tree);
                return record ? Math.round(record.memoryBytes / 1024) : 0; // Convert to KB
            }),
            backgroundColor: trees.map(t => colors[t]),
            borderColor: trees.map(t => colors[t] + '80'),
            borderWidth: 1
        }]
    };
    
    buildChart('memory', 'bar', ctx, data, 'KB');
}

/**
 * Update Traversal Time chart
 */
function updateTraversalChart(currentData, trees) {
    const ctx = document.getElementById('traversalChart').getContext('2d');
    
    // Get traversal data for this dataset and size
    const traversalRecords = trees.map(tree => {
        return rawData.find(d => 
            d.tree === tree && 
            d.operation === 'Traversal' &&
            d.dataset === currentData[0]?.dataset &&
            d.inputSize === currentData[0]?.inputSize
        );
    });
    
    const data = {
        labels: trees,
        datasets: [{
            label: 'Traversal Time',
            data: traversalRecords.map(r => r ? r.executionTimeMs : 0),
            backgroundColor: trees.map(t => colors[t]),
            borderColor: trees.map(t => colors[t] + '80'),
            borderWidth: 1
        }]
    };
    
    buildChart('traversal', 'bar', ctx, data, 'Time (ms)');
}

/**
 * Update Range Query Time chart
 */
function updateRangeQueryChart(currentData, trees) {
    const ctx = document.getElementById('specialChart').getContext('2d');
    
    // Get range query data for this dataset and size
    const rangeRecords = trees.map(tree => {
        return rawData.find(d => 
            d.tree === tree && 
            d.operation === 'Range Query' &&
            d.dataset === currentData[0]?.dataset &&
            d.inputSize === currentData[0]?.inputSize
        );
    });
    
    const data = {
        labels: trees,
        datasets: [{
            label: 'Range Query Time',
            data: rangeRecords.map(r => r ? r.executionTimeMs : 0),
            backgroundColor: trees.map(t => colors[t]),
            borderColor: trees.map(t => colors[t] + '80'),
            borderWidth: 1
        }]
    };
    
    buildChart('special', 'bar', ctx, data, 'Time (ms)');
}

// ============================================================================
// Best Performers Calculation
// ============================================================================

/**
 * Calculate and display best performers
 */
function calculateBestPerformersOverall() {
    if (rawData.length === 0) {
        console.warn('[BestPerformers] No data available');
        return;
    }
    
    // Find max size to evaluate scaling performance
    const maxSize = Math.max(...rawData.map(d => d.inputSize));
    const maxSizeData = rawData.filter(d => d.inputSize === maxSize);
    
    const findBest = (filterFn, metricFn) => {
        const filtered = maxSizeData.filter(filterFn);
        if (filtered.length === 0) return 'N/A';
        const best = filtered.reduce((prev, curr) => 
            metricFn(prev) < metricFn(curr) ? prev : curr
        );
        return best.tree;
    };
    
    const summary = {
        'Fastest Search (100K)': findBest(
            d => d.operation === 'Search', 
            d => d.executionTimeMs
        ),
        'Fastest Insert (100K)': findBest(
            d => d.operation === 'Insert', 
            d => d.executionTimeMs
        ),
        'Fastest Delete (100K)': findBest(
            d => d.operation === 'Delete', 
            d => d.executionTimeMs
        ),
        'Best Range Query (100K)': findBest(
            d => d.operation === 'Range Query', 
            d => d.executionTimeMs
        ),
        'Lowest Height (Insert)': findBest(
            d => d.operation === 'Insert', 
            d => d.maxHeight
        ),
        'Fewest Rotations (Insert, AVL/RB)': findBest(
            d => d.operation === 'Insert' && 
                 (d.tree === 'AVL' || d.tree === 'Red-Black'), 
            d => d.singleRotations + d.doubleRotations
        ),
        'Best for Sorted Input': findBest(
            d => d.operation === 'Insert' && d.dataset === 'Sorted', 
            d => d.executionTimeMs
        ),
        'Least Memory/<br>Node (100K)': findBest(
            d => d.operation === 'Insert', 
            d => d.memoryBytes / d.inputSize
        )
    };
    
    displayBestPerformers(summary);
}

/**
 * Display best performers in the sidebar
 */
function displayBestPerformers(summary) {
    const ul = document.getElementById('winnersList');
    ul.innerHTML = '';
    
    Object.entries(summary).forEach(([category, winner]) => {
        const li = document.createElement('li');
        li.innerHTML = `
            <span>${category}</span>
            <span class="winner-tree" style="color: ${colors[winner] || '#fff'}; font-weight: bold">
                ${winner}
            </span>
        `;
        ul.appendChild(li);
    });
    
    console.log('[BestPerformers] Calculated and displayed best performers');
}

// ============================================================================
// Table Population
// ============================================================================

/**
 * Populate the metrics table
 */
function populateTable(currentData) {
    const tbody = document.getElementById('metricsTableBody');
    if (!tbody) {
        console.warn('[Table] Table body not found');
        return;
    }
    
    tbody.innerHTML = '';
    
    if (currentData.length === 0) {
        tbody.innerHTML = '<tr><td colspan="8" style="text-align: center; padding: 2rem;">No data available for this selection</td></tr>';
        return;
    }
    
    currentData.forEach(d => {
        const structOps = d.singleRotations + 
                         d.doubleRotations * 2 + 
                         d.recolorings + 
                         d.splits;
        
        const tr = document.createElement('tr');
        tr.innerHTML = `
            <td><strong style="color: ${colors[d.tree]}">${d.tree}</strong></td>
            <td>${d.operation}</td>
            <td>${d.dataset}</td>
            <td>${d.inputSize.toLocaleString()}</td>
            <td>${d.executionTimeMs.toFixed(4)}</td>
            <td>${structOps}</td>
            <td>${d.maxHeight}</td>
            <td>${d.comparisons.toLocaleString()}</td>
        `;
        tbody.appendChild(tr);
    });
    
    console.log(`[Table] Populated with ${currentData.length} rows`);
}

// ============================================================================
// Initialization
// ============================================================================

/**
 * Initialize the dashboard
 */
async function initializeDashboard() {
    console.log('[Init] Starting dashboard initialization...');
    
    // Load data
    await loadData();
    
    // Perform initial update
    if (isDataLoaded) {
        updateDashboard();
        console.log('[Init] Dashboard initialized successfully');
    } else {
        console.error('[Init] Failed to initialize dashboard - no data loaded');
    }
    
    // Add event listeners for filter changes
    const operationSelect = document.getElementById('operationSelect');
    const datasetSelect = document.getElementById('datasetSelect');
    const sizeSelect = document.getElementById('sizeSelect');
    
    if (operationSelect) {
        operationSelect.addEventListener('change', () => {
            console.log('[Event] Operation filter changed');
            updateDashboard();
        });
    }
    
    if (datasetSelect) {
        datasetSelect.addEventListener('change', () => {
            console.log('[Event] Dataset filter changed');
            updateDashboard();
        });
    }
    
    if (sizeSelect) {
        sizeSelect.addEventListener('change', () => {
            console.log('[Event] Size filter changed');
            updateDashboard();
        });
    }
    
    console.log('[Init] All event listeners attached');
}

// ============================================================================
// DOM Ready Event Listener
// ============================================================================

if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', initializeDashboard);
} else {
    // DOM is already loaded
    initializeDashboard();
}

console.log('[Dashboard] Main script loaded successfully');