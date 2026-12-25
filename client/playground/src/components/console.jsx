import { useId, useState } from 'react'

export default function Console() {
    const [message, setMessage] = useState('')
    const [running, setRunning] = useState(false)
    const [expanded, setExpanded] = useState(false)
    const outputId = useId()

    function toggleConsole() {
        setRunning(!running)
        setExpanded(!running)
        setMessage(running ? '' : 'Executing...')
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
                        className={`h-7 min-w-16 rounded-full px-3 text-xs font-bold text-white motion-safe:transition-colors focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-accent ${running ? 'bg-[#46546a] hover:bg-[#344157]' : 'bg-[#295591] hover:bg-[#214676]'}`}
                        onClick={toggleConsole}
                    >
                        {running ? 'Cancel' : 'Run'}
                    </button>
                    {running && (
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
                    <div role="status" aria-atomic="true" className="run-status">
                        <p className="run-message whitespace-pre-wrap">{message}</p>
                    </div>
                </div>
            </div>
        </section>
    )
}
