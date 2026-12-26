import { useState } from 'react'
import CodeEditor from './code_editor'
import Input from './input'
import Console from './console'
import { examples } from '../examples'

export default function Main({ theme }) {
    const [code, setCode] = useState(examples[0].code)
    const [input, setInput] = useState(examples[0].input)
    const [customInput, setCustomInput] = useState(false)

    function selectExample(example) {
        setCode(example.code)
        if (!customInput) setInput(example.input)
    }

    function editInput(value) {
        setInput(value)
        setCustomInput(Boolean(value.trim()))
    }

    return (
        <main className="flex w-full flex-1 flex-col px-4 py-2 sm:px-6 sm:py-3">
            <div className="grid flex-1 gap-2.5 md:grid-cols-[minmax(0,2fr)_minmax(18rem,1fr)]">
                <section aria-labelledby="editor-heading" className="flex h-80 min-w-0 flex-col overflow-hidden rounded-lg border border-line bg-surface sm:h-96 md:h-auto md:min-h-96">
                    <div className="panel-bar">
                        <h2 id="editor-heading" className="panel-title">IRIS-Editor</h2>
                    </div>
                    <div className="relative min-h-0 flex-1">
                        <div className="absolute inset-0">
                            <CodeEditor theme={theme} code={code} setCode={setCode} />
                        </div>
                    </div>
                </section>

                <div className="flex min-w-0 flex-col gap-2.5">
                    <Input theme={theme} input={input} setInput={editInput} onSelectExample={selectExample} />
                    <Console code={code} input={input} />
                </div>
            </div>
        </main>
    )
}
