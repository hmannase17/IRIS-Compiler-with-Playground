import Editor from '@monaco-editor/react'
import { useId, useState } from 'react'
import { examples } from '../examples'

export default function Input({ theme, input, setInput, onSelectExample }) {
    const [inputExpanded, setInputExpanded] = useState(() => localStorage.getItem('iris-input-expanded') !== 'false')
    const [activeView, setActiveView] = useState('Editor')
    const bodyId = useId()
    const isExpanded = inputExpanded || activeView === 'Examples'

    function setExpanded(expanded) {
        setInputExpanded(expanded)
        localStorage.setItem('iris-input-expanded', String(expanded))
    }

    function selectView(view) {
        setActiveView(view)
        if (view === 'Editor' && !inputExpanded) setExpanded(true)
    }

    function toggleInput() {
        setExpanded(!isExpanded)
        setActiveView('Editor')
    }

    return (
        <section
            aria-labelledby="input-heading"
            className={`flex min-h-0 flex-col overflow-hidden rounded-lg border border-line bg-surface motion-safe:transition-[flex-grow] motion-safe:duration-300 motion-safe:ease-in-out ${isExpanded ? 'md:grow' : 'md:grow-0'}`}
        >
            <div className="panel-bar">
                <h2 id="input-heading" className="panel-title">Input</h2>
                <div className="panel-actions">
                    {['Editor', 'Examples'].map((view) => (
                        <button
                            key={view}
                            type="button"
                            aria-controls={bodyId}
                            aria-pressed={isExpanded && activeView === view}
                            className="rounded-md px-2 py-1 text-xs font-bold text-muted hover:bg-surface aria-pressed:bg-surface aria-pressed:text-accent focus-visible:outline-2 focus-visible:outline-accent"
                            onClick={() => selectView(view)}
                        >
                            {view}
                        </button>
                    ))}
                    <button
                        type="button"
                        aria-label={isExpanded ? 'Hide input' : 'Show input'}
                        aria-controls={bodyId}
                        aria-expanded={isExpanded}
                        className="grid size-7 shrink-0 place-items-center rounded-md text-muted hover:bg-surface hover:text-ink focus-visible:outline-2 focus-visible:outline-accent"
                        onClick={toggleInput}
                    >
                        <span
                            aria-hidden="true"
                            className={`size-2 border-r-2 border-b-2 border-current motion-safe:transition-transform motion-safe:ease-in-out ${isExpanded ? 'rotate-45' : '-rotate-135'}`}
                        />
                    </button>
                </div>
            </div>
            <div id={bodyId} className="iris-reveal flex-1" data-open={isExpanded} inert={!isExpanded}>
                <div className="min-h-0 overflow-auto">
                    <div className="flex h-full min-h-32 flex-col">
                        {activeView === 'Examples' && (
                            <div className="grid grid-cols-[repeat(auto-fit,minmax(min(100%,8rem),1fr))] gap-2 p-3">
                                {examples.map((example) => (
                                    <button key={example.title} type="button"
                                        className="min-h-10 rounded-md border border-line bg-canvas px-2 py-2 text-sm leading-tight font-semibold text-ink transition-colors hover:border-accent hover:bg-accent-soft focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-accent active:text-accent"
                                        onClick={() => {
                                            onSelectExample(example)
                                            selectView('Editor')
                                        }}
                                    >
                                        {example.title}
                                    </button>
                                ))}
                            </div>
                        )}
                        <div hidden={activeView !== 'Editor'} className="relative min-h-32 min-w-0 flex-1">
                            <div className="absolute inset-0">
                                <Editor
                                    height="100%"
                                    defaultLanguage="plaintext"
                                    theme={theme === 'dark' ? 'iris-dark' : 'iris-light'}
                                    value={input}
                                    onChange={(value) => setInput(value ?? '')}
                                    options={{
                                        lineNumbers: 'on',
                                        fontSize: 14,
                                        fontFamily: '"JetBrains Mono", Consolas, monospace',
                                        lineHeight: 22,
                                        padding: { top: 8, bottom: 8 },
                                        minimap: { enabled: false },
                                        automaticLayout: true,
                                        scrollBeyondLastLine: false,
                                    }}
                                />
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </section>
    )
}
