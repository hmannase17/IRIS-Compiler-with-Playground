import { useId, useState, useRef } from 'react'

import '../styles/console.css'

const API_URL = import.meta.env.VITE_API_URL

export default function Console({code , input}) {
    const [message, setMessage] = useState('')
    const [output, setOutput] = useState('')
    const [running, setRunning] = useState(false)
    const [expanded, setExpanded] = useState(false)
    const [status, setStatus] = useState('idle')
    const outputId = useId()

    const controller = useRef(null);  // to avoid 

    function handleCancel() {
        controller.current?.abort();
        setStatus('idle')
    }
    
    async function handleRun(){
        setRunning(true);
        setExpanded(true);
        setStatus("running");
        setOutput('')
        setMessage("Executing...")
        
        controller.current = new AbortController();  // JS API to cancel async operations
        // Create a fresh copy because once aborted it can not be used again

        const bodyContent = {
                    source: code,
                    input: input
                };

        try{  // make a request
            const response = await fetch(API_URL, {
                method: "POST",
                body: JSON.stringify(bodyContent),
                headers: {
                    "Content-Type": "application/json"
                },
                signal: controller.current.signal  // for aborting 
            });

            const res = await response.json();

            if(res.status === "SUCCESS"){
                setMessage(res.message)
                setOutput(res.output)
                setStatus("passed")

                // print AST, future
            }
            else if(res.status === "TLE") {
                setMessage("Time Limit Exceeded");
                setStatus("failed")
            }
            else if(res.status === "MLE") {
                setMessage("Memory Limit Exceeded");
                setStatus("failed")
            }
            else if(res.status === "CE") {
                setMessage(`Compilation Error \n${res.message}`);                
                setStatus("failed")
            }
            else if(res.status === "RE") {
                setMessage(res.message || "Run Time Error");
                setStatus("failed")
            }
            else {
                setMessage(res.message || "Server Error")
                setStatus("failed")
            }
        }
        catch(e) {
            if (e.name === "AbortError") {
                setStatus("idle")
                setMessage("Execution cancelled")
            } else {
                setStatus("failed")
                setMessage("Server Error")
            }
        }
        finally{
            // setStatus("idle")   // do not change here or we lose the colour immediately
            controller.current = null;
            setRunning(false);
        }
    }

    return (
        <section
            aria-labelledby="console-heading"
            className={`flex min-h-0 flex-col overflow-hidden rounded-lg border border-line bg-surface motion-safe:transition-[flex-grow] motion-safe:duration-300 motion-safe:ease-in-out ${expanded ? 'md:grow-[2]' : 'md:grow-0'}`}
        >
            <div className="panel-bar">
                <h2 id="console-heading" className="panel-title">Console</h2>
                <div className="panel-actions">
                    <button
                        type="button"
                        aria-controls={outputId}
                        className={`h-7 min-w-16 rounded-full px-3 text-xs font-bold text-surface hover:opacity-90 motion-safe:transition-colors focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-accent ${running ? 'bg-muted' : 'bg-accent'}`}
                        onClick={running ? handleCancel : handleRun}
                    >
                        {running ? 'Cancel' : 'Run'}
                    </button>
                    {message && (
                        <button
                            type="button"
                            aria-label={expanded ? 'Hide output' : 'Show output'}
                            aria-expanded={expanded}
                            aria-controls={outputId}
                            className="grid size-7 place-items-center rounded-md text-muted hover:bg-surface hover:text-ink focus-visible:outline-2 focus-visible:outline-accent"
                            onClick={() => setExpanded(!expanded)}
                        >
                            <span aria-hidden="true" className={`size-2 border-r-2 border-b-2 motion-safe:transition-transform ${expanded ? 'rotate-45' : '-rotate-135'}`} />
                        </button>
                    )}
                </div>
            </div>
            <div id={outputId} className="iris-reveal flex-1" data-open={expanded} inert={!expanded}>
                <div className="min-h-0 overflow-auto">
                    <div role="status" aria-atomic="true" className="run-status" data-status={status}>
                        <p className="run-message whitespace-pre-wrap">{message}</p>
                        {output && <pre className="program-output max-w-full whitespace-pre-wrap text-left font-mono break-all">{output}</pre>}
                    </div>
                </div>
            </div>
        </section>
    )
}
