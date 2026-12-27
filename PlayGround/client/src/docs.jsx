import { useEffect, useRef, useState } from 'react'
import { marked } from 'marked'
import logo from './assets/images/iris-logo.png'
import { examples } from './examples'
import language from '../../../docs/language.md?raw'
import compiler from '../../../README.md?raw'
import playground from '../../README.md?raw'
import './index.css'
import './styles/docs.css'

const source = 'https://github.com/hmannase17/IRIS-Compiler-with-Playground/blob/main/'
const intro = [
    'IRIS is a statically typed language that compiles to native Windows x64 programs. Try a short program in the playground, then follow the same code through the compiler.',
    '### Print a greeting',
    'Open the [playground](/playground/) and select **Hello, IRIS** under **Input → Examples**. The editor starts with this program.',
    '```text\n' + examples[0].code + '```',
    'Press **Run**. The console prints **Hello, IRIS!** on its own line.',
    '### How it works',
    '- `start` is the entry point. The arrow points to its return type, `int`.\n- `print` writes its argument followed by a newline.\n- `return 0;` signals success to the playground.',
    '### Try it with input',
    'Replace the greeting with `print(get());` and enter `42` in the Input editor. Run again to see the value you entered.',
].join('\n\n')

// Reuse the repository guides so the website and Markdown examples stay in sync.
function section(markdown, title, depth = 2) {
    const heading = '#'.repeat(depth) + ' ' + title
    const lines = markdown.replaceAll('\r', '').split('\n')
    const start = lines.indexOf(heading)
    if (start < 0) throw new Error('Missing documentation section: ' + heading)
    const rest = lines.slice(start + 1)
    const end = rest.findIndex(line => new RegExp('^#{1,' + depth + '} ').test(line))
    return rest.slice(0, end < 0 ? undefined : end).join('\n').trim()
}

const setup = playground.slice(playground.indexOf('## Prerequisites'), playground.indexOf('## Run API'))
const pages = [
    ['Start here', 'introduction', 'Your first IRIS program', intro],
    ['Start here', 'run-an-example', 'Command line', section(compiler, 'Run an example')],
    ['Start here', 'setup', 'Playground setup', setup],
    ...['Source and types', 'Functions and scope', 'Input and output', 'Expressions and control flow', 'Grammar']
        .map(title => ['Language', title.toLowerCase().replaceAll(' ', '-'), title, section(language, title, title === 'Grammar' ? 2 : 3)]),
    ['Examples', 'sum-a-range', 'Sum a range', section(language, 'Sum a range')],
    ['Examples', 'recursion', 'Recursion', section(language, 'Recursion')],
    ['Examples', 'diagnostics', 'Read a diagnostic', section(language, 'Read a diagnostic')],
    ['Internals', 'stages', 'Compiler stages', section(compiler, 'Compiler stages')],
    ['Internals', 'ast', 'Example AST', section(compiler, 'Example AST')],
    ['Internals', 'api', 'Run API', section(playground, 'Run API')],
    ['Internals', 'limits', 'Execution limits', section(playground, 'Execution limits')],
    ['Internals', 'troubleshooting', 'Troubleshooting', section(playground, 'Troubleshooting')],
].map(([group, id, title, body]) => ({
    group, id, title,
    body: body.replace(/<\/?details>|<summary>.*?<\/summary>/g, '')
        .replace(/\]\((?:\.\.\/)?(IRIS-Compiler\/|server\/)/g, (_, dir) =>
            '](' + source + (dir === 'server/' ? 'PlayGround/server/' : dir))
        .replace(/^## /gm, '### ')
}))

const syntax = /\*\*[\s\S]*?\*\*|"[^"\n]*"|'[^'\n]*'|\b(?:int|flt|void|ch|if|elseif|else|while|for|from|to|step|skip|getout|return|AND|OR|NOT|XOR|NAND)\b|\b\d+(?:\.\d+)?\b|\b\w+(?=\s*(?:\(|->))|->/g

function highlight(code) {
    const parts = []
    let start = 0
    for (const match of code.matchAll(syntax)) {
        const word = match[0]
        const kind = /^\*/.test(word) ? 'comment' : /^['"]/.test(word) ? 'string'
            : /^\d/.test(word) ? 'number' : /^(print|get|min|max|start|factorial)$/.test(word) ? 'function' : 'keyword'
        parts.push(code.slice(start, match.index), <span key={match.index} className={'tok-' + kind}>{word}</span>)
        start = match.index + word.length
    }
    return [...parts, code.slice(start)]
}

function Snippet({ text, lang }) {
    const [label, setLabel] = useState('Copy')
    const iris = lang === 'text' && text.includes('start ->')
    async function copy() {
        try {
            await navigator.clipboard.writeText(text)
            setLabel('Copied')
        } catch {
            setLabel('Select code to copy')
        }
        setTimeout(() => setLabel('Copy'), 2000)
    }
    return <div className="snippet">
        <div><span>{iris ? 'IRIS' : lang}</span><button onClick={copy} aria-live="polite">{label}</button></div>
        <pre tabIndex={0}><code>{iris ? highlight(text) : text}</code></pre>
    </div>
}

// Only repository Markdown is rendered. Search and URL values never become HTML.
function Article({ page }) {
    return marked.lexer(page.body).map((token, index) => {
        if (token.type === 'code') return <Snippet key={index} {...token} />
        if (token.type === 'space') return null
        const html = marked.parser([token]).replaceAll('<h3>', '<h2>').replaceAll('</h3>', '</h2>')
        return <div key={index} className={token.type} dangerouslySetInnerHTML={{ __html: html }} />
    })
}

export default function Docs() {
    const [hash, setHash] = useState(location.hash)
    const [query, setQuery] = useState('')
    const [dark, setDark] = useState(() => localStorage.getItem('iris-theme') === 'dark')
    const search = useRef(null)
    const current = pages.find(p => '#' + p.id === hash) ?? pages[0]
    const index = pages.indexOf(current)
    const visible = pages.filter(p => (p.title + ' ' + p.body).toLowerCase().includes(query.trim().toLowerCase()))
    useEffect(() => {
        function change() {
            setHash(location.hash)
            setQuery('')
            window.scrollTo(0, 0)
        }
        function key(event) {
            if (event.key === '/' && event.target !== search.current) {
                event.preventDefault()
                search.current.focus()
            }
        }
        window.addEventListener('hashchange', change)
        window.addEventListener('keydown', key)
        return () => {
            window.removeEventListener('hashchange', change)
            window.removeEventListener('keydown', key)
        }
    }, [])
    useEffect(() => {
        document.title = current.title + ' | IRIS Docs'
    }, [current])
    function toggle() {
        localStorage.setItem('iris-theme', dark ? 'light' : 'dark')
        setDark(!dark)
    }
    return <div className={'guide font-sans' + (dark ? ' dark' : '')}>
        <header><div>
            <a className="wordmark" href="/" aria-label="IRIS home"><img src={logo} alt="" />IRIS <span>Docs</span></a>
            <a className="open-editor" href="/playground/">Playground ↗</a>
            <button className="theme" aria-label={dark ? 'Use light theme' : 'Use dark theme'} onClick={toggle}>
                <span className={dark ? 'iris-sun' : 'iris-moon'} />
            </button>
        </div></header>
        <div className="reading">
            <aside>
                <label className="search">
                    <svg viewBox="0 0 24 24" width="18" fill="none" stroke="currentColor" strokeWidth="2" aria-hidden="true"><circle cx="10" cy="10" r="7"/><path d="M15 15l6 6"/></svg>
                    <input type="search" ref={search} aria-label="Search documentation" placeholder="Search docs" value={query}
                        onChange={e => setQuery(e.target.value)}
                        onKeyDown={e => {
                            if (e.key === 'Escape') setQuery('')
                            if (e.key === 'Enter' && visible.length) {
                                location.hash = visible[0].id
                                setQuery('')
                                search.current.blur()
                            }
                        }} />
                    <kbd>/</kbd>
                </label>
                <select value={current.id} aria-label="Choose a topic" onChange={e => {location.hash = e.target.value}}>
                    {pages.map(p => <option key={p.id} value={p.id}>{p.title}</option>)}
                </select>
                <nav className={query ? 'matches' : ''} aria-label="Documentation">
                    {visible.map((p, i) => <div key={p.id}>
                        {visible[i-1]?.group !== p.group && <h2>{p.group}</h2>}
                        <a href={'#' + p.id} aria-current={p === current ? 'page' : undefined} onClick={() => setQuery('')}>{p.title}</a>
                    </div>)}
                    {!visible.length && <p role="status">No matching topics. Try “function” or “loop”.</p>}
                </nav>
            </aside>
            <main>
                <div className="chapter">{current.group}</div>
                <h1>{current.title}</h1>
                <article><Article key={current.id} page={current} /></article>
                <nav className="pager" aria-label="Adjacent topics">
                    {index > 0 && <a href={'#' + pages[index-1].id}>← {pages[index-1].title}</a>}
                    {index+1 < pages.length && <a className="next" href={'#' + pages[index+1].id}>{pages[index+1].title} →</a>}
                </nav>
            </main>
        </div>
    </div>
}

