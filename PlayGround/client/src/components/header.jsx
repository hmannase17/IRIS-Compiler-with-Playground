import Animation from './animation'
import logo from '../assets/images/iris-logo.png'

const docsUrl = import.meta.env.VITE_DOCS_URL || '/docs/'

export default function Header({ theme, onToggleTheme }) {
    const isDark = theme === 'dark'
    const themeLabel = isDark ? 'Switch to light mode' : 'Switch to dark mode'

    return (
        <header className="border-b border-line bg-surface px-4 py-3 sm:px-6">
            <div className="grid grid-cols-[1fr_auto_1fr] items-center gap-x-3 sm:gap-x-6">
                <a href="/" aria-label="IRIS home" className="flex items-center justify-self-start gap-2">
                    <img className="size-8 shrink-0 rounded-lg object-contain sm:size-10" src={logo} alt="" />
                    <h1 className="font-display text-xl leading-none font-bold tracking-tight sm:text-2xl">IRIS</h1>
                </a>

                <div className="min-w-0 overflow-hidden text-center font-mono text-xs text-muted">
                    <Animation />
                </div>

                <div className="flex items-center justify-self-end gap-2">
                    <a
                        className="group inline-flex h-8 items-center gap-1.5 px-1.5 text-sm font-semibold text-ink transition-colors hover:text-accent focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-accent"
                        href={docsUrl} target="_blank" rel="noopener noreferrer"
                    >
                        <span className="relative after:absolute after:inset-x-0 after:-bottom-0.5 after:h-px after:origin-left after:scale-x-[0.45] after:bg-current group-hover:after:scale-x-100 group-focus-visible:after:scale-x-100 motion-safe:after:transition-transform">Docs</span> 
                    </a>
                    <button
                        type="button"
                        aria-label={themeLabel}
                        title={themeLabel}
                        className="grid size-8 place-items-center rounded-full border border-line bg-canvas text-accent transition-colors hover:border-accent hover:bg-accent-soft focus-visible:outline-2 focus-visible:outline-accent"
                        onClick={onToggleTheme}
                    >
                        <span aria-hidden="true" className={isDark ? 'iris-sun' : 'iris-moon'} />
                    </button>
                </div>
            </div>
        </header>
    )
}
