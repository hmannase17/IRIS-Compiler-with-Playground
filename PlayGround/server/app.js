const express = require("express");
const fs = require("node:fs/promises");  // for async await
const path = require('node:path');
const os = require('node:os');

const { promisify } = require("node:util");   // to convert the function into promise as we are usiing async/await
const { execFile } = require("node:child_process");  // to run another program

const execute = promisify(execFile);

const app = express();

const buckets = new Map();   // Map for storing ip

require("dotenv").config();

const PORT = process.env.PORT;
const bucketCapacity = Number(process.env.BUCKET_SIZE ?? 5);
const refillRate = Number(process.env.REFILL_RATE ?? 1);
const expiryTime = Math.ceil(bucketCapacity / refillRate) * 1000;
const maxProcesses = Number(process.env.MAX_PROCESSES ?? 5);
const maxQueueSize = Number(process.env.MAX_QUEUE_SIZE ?? 12);
let availableSlots = maxProcesses;
const processQ = [];

const FRONTEND_URL = process.env.FRONTEND_URL;

app.listen(PORT, '127.0.0.1', ()=>{console.log(`Server is active on port ${PORT}`)})

// CORS
app.use('/api/run', (req, res, next) => {
    const origin = req.get('Origin');
    if (!origin || origin !== FRONTEND_URL) return res.sendStatus(403);

    res.set('Access-Control-Allow-Origin', origin);
    res.vary('Origin');  
    if (req.method !== 'OPTIONS') return next();  // not preflight request

    res.set('Access-Control-Allow-Methods', 'POST');
    res.set('Access-Control-Allow-Headers', 'Content-Type');
    res.sendStatus(204);
});


app.use(express.json());

// the endpoint
app.post('/api/run', rateLimiter, concurrencyLimiter(handleSource));  // rate Limiting , using token bucket

async function handleSource(req, res){
    // Extract source program and input
    const source = req.body?.source;
    const input = req.body?.input ?? '';

    if (typeof source !== 'string' || !source.trim() || typeof input !== 'string') return res.status(400).json({ status: 'ERROR', output: '', message: 'Provide source code and plain text input.' });

    // Write source in a file 
    const folderName = await fs.mkdtemp(path.join(os.tmpdir(), 'iris-'));  // create a separate directory each time

    const controller = new AbortController();  // to abort a process mid way
    const cancel = () => controller.abort();  // a callback to abort
    res.once('close', cancel);

    try {
        if (res.destroyed) return;  // already destroyed
        await fs.writeFile(path.join(folderName, 'input.iris'), source);

        // Generate assembly.asm beside input.iris
        const assembly = await callCompiler(folderName, controller.signal);

        // Link Assembler
        const executable = await linkAssembler(assembly, controller.signal);

        // execute Program 
        const result = await executeProgram(executable, input, controller.signal);

        // update res status and respond back
        res.json({ output: '', ...result });

    } catch (error) {
        if (controller.signal.aborted) return;
        if (typeof error.code === 'number' && error.stderr) return res.json({ status: 'CE', output: '', message: error.stderr.trim() });
        res.status(500).json({ status: 'ERROR', output: '', message: 'Unable to build or launch the program.' });
    
    } finally {
        res.off('close', cancel);
        await fs.rm(folderName, { recursive: true, force: true, maxRetries: 3 }); // remove the directory
    }
}

async function callCompiler(folderName, signal){
    const compilerPath = path.resolve(__dirname,"../../IRIS-Compiler/src/iris.exe");  // which executable to call
    const sourcePath = path.join(folderName, "input.iris");  // CLI arguments

    await execute(compilerPath, [sourcePath], {
        cwd: folderName,
        signal, timeout: 5000
    });
    return path.join(folderName, "assembly.asm");
}

async function linkAssembler(assembly, signal) {
    const folderName = path.dirname(assembly);
    const executable = path.join(folderName, 'program.exe');

    await execute('gcc.exe', [
        '-x', 'assembler', assembly,
        '-o', executable
    ], {
        cwd: folderName,
        signal, timeout: 5000
    });
    return executable;
}

async function executeProgram(executable, input, signal) {
    signal.throwIfAborted();
    const startedAt = performance.now();  // start time

    const sandbox = path.join(__dirname, 'sandbox.exe');
    const profile = require('node:crypto').randomUUID();  // create a random profile

    // give separate allowed environments to them, not all
    // We do not want the child process to inherit other environmnent Variables
    // Pass only safe and required env
    const env = {};
    for (const key of ['SystemRoot', 'WINDIR', 'USERPROFILE', 'LOCALAPPDATA', 'APPDATA', 'TEMP', 'TMP', 'ProgramData', 'ProgramFiles', 'PUBLIC']) if (process.env[key]) env[key] = process.env[key];
    
    // To run - sandbox.exe <profile-id> <program.exe-path>
    const pending = execute(sandbox, [profile, executable], {
        env,
        cwd: path.dirname(executable),
        signal,
        timeout: 5000,
        maxBuffer: 1024*1024,   
        windowsHide: true  // prevents a visible condole launching executable
    });

    // Node JS starts sandbox.exe and returns a promise with properties in child
    // pending.child is the running sandbox process

    // A program can exit without reading all the supplied input.
    // EPIPE -> Attempting to write to a closed pipe, if the input is too high but not needed at all
    pending.child.stdin.on('error', (error) => {  
        if (error.code !== 'EPIPE' && error.code !== 'EOF') console.error(error);
    });
    pending.child.stdin.end(input);  // providing input

    try {
        const { stdout } = await pending;
        const time = Math.round(performance.now() - startedAt);
        return { status: 'SUCCESS', message: `Executed in ${time}ms`, output: stdout, time };
    } catch (error) {
        if (signal.aborted) throw error;
        if (error.code === 'ERR_CHILD_PROCESS_STDIO_MAXBUFFER') return { status: 'RE', message: 'Output limit exceeded.' };
        if (error.code === 125) throw new Error(error.stderr);  // sandbox error
        if (error.killed || error.code === 124) return { status: 'TLE', message: 'Time limit exceeded.' };
        if (typeof error.code !== 'number' && !error.signal) throw error;   // unexpecteed error
        return { status: 'RE', message: error.stderr?.trim() || 'Program exited abnormally.' };   // return runtime error if any
    } finally {
        await execute(sandbox, [profile, '--cleanup'], { windowsHide: true });  // delete the profile
    }
}


function rateLimiter(req, res, next){

    const ip = req.ip;

    if(!buckets.has(ip)){
        buckets.set(ip, {
            tokens: bucketCapacity-1,  // assuming consumed first request
            lastRefill: Date.now()
        })
    }
    else {
        const bucket = buckets.get(ip);
        const now = Date.now();
        const timeElapsed = now - bucket.lastRefill;

        if(timeElapsed >= 1000){
            const elapsedSeconds = Math.floor(timeElapsed / 1000);

            bucket.tokens = Math.min(bucket.tokens + refillRate * elapsedSeconds, bucketCapacity);
            bucket.lastRefill += elapsedSeconds * 1000;
        }

        if(bucket.tokens < 1) {
            return res.status(429).json({
                message: "Take it easy, man!",
                status: "failed"
            });
        }
        bucket.tokens--;  // consume token
    }
    next();
}


function cleanUpMap(){
    const now = Date.now();
    for (const [ip, bucket] of buckets) if(now - bucket.lastRefill >= expiryTime) buckets.delete(ip);
}

setInterval(cleanUpMap, 60000).unref();  // unref() it tells node that this shouldn't keep the process alive, that is run this until app.listen() is active
// if the user is not active

function concurrencyLimiter(handler){
    return async function(req, res, next){
        if(availableSlots === 0 && processQ.length >= maxQueueSize){
            return res.status(503).json({
                message: "Server is too busy right now!",
                status: "failed"
            });
        }

        const allotted = await acquire(res);
        if(!allotted) return;  // Request was cancelled while waiting

        try{
            if(res.destroyed) return;
            await handler(req, res);  // execute handleSource
        }
        finally{
            release();  // always release the slot, no matter what
        }
    }
}

function acquire(res){
    if(availableSlots > 0){
        availableSlots--;
        return true;
    }

    // No available slot, wait in queue, we create a pending promise
    return new Promise((resolve) => {
        const entry = {resolve, res, cancel};  // queue entry

        function cancel(){
            const index = processQ.indexOf(entry);
            if(index !== -1){
                processQ.splice(index, 1);  // remove this from queue
                resolve(false);  // cancelled, no slot acquired
            }
        }

        res.once('close', cancel);  // Listen for client disconnection
        processQ.push(entry);
        if(res.destroyed) cancel();
    });
}

function release(){
    while(processQ.length > 0){
        const entry = processQ.shift(); // oldest waiting request
        entry.res.off('close', entry.cancel); // Remove waiting cancellation listener

        if(entry.res.destroyed){
            entry.resolve(false);
            continue;
        }

        // Transfer the slot directly to the waiting request
        entry.resolve(true);
        return;
    }
   availableSlots++;
}