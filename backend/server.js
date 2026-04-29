const express = require('express');
const cors = require('cors');
const { execFile } = require('child_process');
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');

const app = express();
const PORT = process.env.PORT || 3000;

app.use(cors());
app.use(express.json());

// Dynamic CLI path discovery
function findCliPath() {
    const basePath = path.join(__dirname, '..');
    const candidates = [
        path.join(basePath, 'build', 'tree_cli'),                 // Linux/macOS default
        path.join(basePath, 'build', 'Debug', 'tree_cli'),       // macOS/Linux Debug
        path.join(basePath, 'build', 'Release', 'tree_cli'),     // macOS/Linux Release
        path.join(basePath, 'build', 'tree_cli.exe'),            // Windows MinGW default
        path.join(basePath, 'build', 'Debug', 'tree_cli.exe'),  // Windows Debug
        path.join(basePath, 'build', 'Release', 'tree_cli.exe') // Windows Release
    ];

    for (const p of candidates) {
        if (fs.existsSync(p) && fs.statSync(p).isFile()) {
            console.log(`Found tree_cli at: ${p}`);
            return p;
        }
    }
    // Fallback: try to locate using 'find' command
    try {
        const result = require('child_process').execSync('find . -name "tree_cli" -type f 2>/dev/null | head -1', {
            cwd: basePath,
            encoding: 'utf8'
        }).trim();
        if (result) return result;
    } catch(e) {}
    return null;
}

let CLI_PATH = findCliPath();
if (!CLI_PATH) {
    console.error("ERROR: Could not find tree_cli executable. Please build the project first.");
    process.exit(1);
}

async function executeTreeCli(type, actions, extra = {}) {
    return new Promise((resolve, reject) => {
        const tempId = crypto.randomBytes(8).toString('hex');
        const inputPath = path.join(__dirname, `temp_input_${tempId}.json`);

        const inputData = { actions, ...extra };
        fs.writeFileSync(inputPath, JSON.stringify(inputData));

        console.log(`Running CLI... type: ${type}, actions: ${actions.length}`);

        execFile(CLI_PATH, ['--type', type, '--input', inputPath], (error, stdout, stderr) => {
            if (fs.existsSync(inputPath)) {
                fs.unlinkSync(inputPath);
            }

            if (error) {
                console.error("CLI Execution Error:", stderr);
                return resolve({
                    status: "error",
                    message: "CLI failed: " + (stderr || error.message)
                });
            }

            try {
                const response = JSON.parse(stdout.trim());
                resolve(response);
            } catch (e) {
                console.error("JSON Parse Error on STDOUT:", stdout);
                resolve({
                    status: "error",
                    message: "Invalid output from CLI",
                    details: stderr ? stderr.substring(0, 200) : undefined
                });
            }
        });
    });
}

// Main tree API
app.post('/api/tree', async (req, res) => {
    const { type, actions } = req.body;
    
    if (!type || !Array.isArray(actions)) {
        return res.status(400).json({ status: "error", message: "Invalid input or operation" });
    }
    
    const result = await executeTreeCli(type, actions);
    res.json(result);
});

// Simulation APIs
const simulations = ['memory', 'database', 'expression', 'network', 'filesystem', 'search'];

for (const sim of simulations) {
    app.post(`/api/simulation/${sim}`, async (req, res) => {
        const { actions = [], treeType, ...rest } = req.body;
        let type = sim;
        if (sim === 'database') type = 'bplus';
        if (sim === 'filesystem') type = 'fs';
        if (sim === 'expression') type = 'expr';

        let extra = {};
        if (sim === 'search' && treeType) {
            extra.baseTree = treeType;
        }

        // Preprocess actions for specific simulations if needed
        let processedActions = actions;
        if (sim === 'database') {
            // Database actions may include extra data (e.g., "insert:123:John"). Keep only the integer part.
            processedActions = actions.map(a => {
                const colon = a.indexOf(':');
                if (colon === -1) return a;
                const op = a.substr(0, colon);
                const remainder = a.substr(colon + 1);
                // Extract leading integer from remainder
                const match = remainder.match(/^\d+/);
                if (match) return op + ':' + match[0];
                return a; // fallback
            });
        }

        const result = await executeTreeCli(type, processedActions, extra);
        res.json(result);
    });
}

// Serve dashboard frontend locally if desired, or let it be run independently
app.use(express.static(path.join(__dirname, '..', 'dashboard')));

app.listen(PORT, () => {
    console.log(`Backend Bridge running on http://localhost:${PORT}`);
});
