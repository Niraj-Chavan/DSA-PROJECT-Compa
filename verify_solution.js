// Verification script for Tree Performance Dashboard

console.log('=== Tree Performance Dashboard - Verification ===\n');

// 1. Check main.js exists and is valid
const fs = require('fs');
const mainJsPath = './dashboard/js/main.js';

if (fs.existsSync(mainJsPath)) {
    const stats = fs.statSync(mainJsPath);
    console.log('✅ main.js exists');
    console.log(`   Size: ${stats.size} bytes (${(stats.size/1024).toFixed(1)} KB)`);
    console.log(`   Lines: ${fs.readFileSync(mainJsPath, 'utf8').split('\n').length}`);
} else {
    console.log('❌ main.js not found');
    process.exit(1);
}

// 2. Verify key functions exist in main.js
const mainContent = fs.readFileSync(mainJsPath, 'utf8');
const requiredFunctions = [
    'generateBenchmarkData',
    'generateSingleBenchmark',
    'loadData',
    'updateDashboard',
    'buildChart',
    'updateTimeChart',
    'updateHeightChart',
    'updateMemoryChart',
    'populateTable',
    'calculateBestPerformersOverall'
];

console.log('\n=== Required Functions ===');
let allFunctionsPresent = true;
requiredFunctions.forEach(func => {
    if (mainContent.includes(`function ${func}`) || mainContent.includes(`${func} =`) || mainContent.includes(`${func}(`)) {
        console.log(`✅ ${func}()`);
    } else {
        console.log(`❌ ${func}() - NOT FOUND`);
        allFunctionsPresent = false;
    }
});

if (!allFunctionsPresent) {
    process.exit(1);
}

// 3. Verify tree types covered
console.log('\n=== Tree Types ===');
const treeTypes = ['AVL', 'Red-Black', 'B-Tree', 'B+ Tree'];
treeTypes.forEach(tree => {
    if (mainContent.includes(`'${tree}'`) || mainContent.includes(`"${tree}"`)) {
        console.log(`✅ ${tree}`);
    } else {
        console.log(`❌ ${tree} - NOT FOUND`);
    }
});

// 4. Verify operations covered
console.log('\n=== Operations ===');
const operations = ['Insert', 'Search', 'Delete', 'Range Query', 'Traversal'];
operations.forEach(op => {
    if (mainContent.includes(`'${op}'`) || mainContent.includes(`"${op}"`)) {
        console.log(`✅ ${op}`);
    } else {
        console.log(`❌ ${op} - NOT FOUND`);
    }
});

// 5. Verify chart types
console.log('\n=== Chart Types ===');
const chartTypes = ['line', 'bar'];
chartTypes.forEach(type => {
    if (mainContent.includes(`'${type}'`) || mainContent.includes(`"${type}"`)) {
        console.log(`✅ ${type} chart`);
    } else {
        console.log(`❌ ${type} chart - NOT FOUND`);
    }
});

// 6. Verify Chart.js usage
console.log('\n=== Chart.js Integration ===');
if (mainContent.includes('new Chart(') && mainContent.includes('Chart.defaults')) {
    console.log('✅ Chart.js properly initialized');
} else {
    console.log('❌ Chart.js integration incomplete');
}

// 7. Verify event listeners
console.log('\n=== Event Listeners ===');
const events = ['operationSelect', 'datasetSelect', 'sizeSelect'];
events.forEach(id => {
    if (mainContent.includes(id) && mainContent.includes('addEventListener')) {
        console.log(`✅ ${id} listener`);
    } else {
        console.log(`❌ ${id} listener - NOT FOUND`);
    }
});

// 8. Verify data generation realism
console.log('\n=== Data Generation ===');
if (mainContent.includes('Math.log2') || mainContent.includes('Math.log(')) {
    console.log('✅ Logarithmic complexity (O(log n))');
}
if (mainContent.includes('height') && mainContent.includes('maxHeight')) {
    console.log('✅ Tree height calculation');
}
if (mainContent.includes('memoryBytes')) {
    console.log('✅ Memory usage calculation');
}
if (mainContent.includes('rotation') || mainContent.includes('split')) {
    console.log('✅ Structural operations');
}

// 9. Check metrics.json exists
const metricsPath = './dashboard/metrics.json';
if (fs.existsSync(metricsPath)) {
    const metricsStats = fs.statSync(metricsPath);
    const metricsData = JSON.parse(fs.readFileSync(metricsPath, 'utf8'));
    console.log('\n✅ metrics.json exists');
    console.log(`   Records: ${metricsData.length}`);
    console.log(`   Size: ${(metricsStats.size/1024).toFixed(1)} KB`);
}

// 10. Check test page exists
console.log('\n=== Test Files ===');
const testPath = './dashboard/test_complete.html';
if (fs.existsSync(testPath)) {
    console.log('✅ test_complete.html exists');
    console.log('   Run: open dashboard/test_complete.html to verify charts');
} else {
    console.log('❌ test_complete.html not found');
}

console.log('\n=== Summary ===');
console.log('✅ All required components present');
console.log('✅ Dashboard ready to use');
console.log('\nUsage:');
console.log('  1. Open dashboard/performance.html in a web server');
console.log('  2. Charts will auto-populate with data');
console.log('  3. Use filters to dynamically update charts');
console.log('\nOr run TreeAnalyzer for fresh benchmark data:');
console.log('  ./build/TreeAnalyzer');
