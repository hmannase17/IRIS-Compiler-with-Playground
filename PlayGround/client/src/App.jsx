import { useState } from 'react'
import Header from './components/header'
import Main from './components/main'
import Footer from './components/footer'

const themeKey = 'iris-theme'

function getInitialTheme() {
    const savedTheme = localStorage.getItem(themeKey)
    if (savedTheme === 'light' || savedTheme === 'dark') {
        return savedTheme
    }
    return 'light'
}

export default function App() {
    const [theme, setTheme] = useState(getInitialTheme)

    function toggleTheme() {
        const nextTheme = theme === 'dark' ? 'light' : 'dark'
        setTheme(nextTheme)
        localStorage.setItem(themeKey, nextTheme)
    }

    return (
        <div className={theme === 'dark' ? 'dark' : undefined}>
            <div className="flex min-h-svh flex-col bg-canvas font-sans text-sm text-ink">
                <Header theme={theme} onToggleTheme={toggleTheme} />
                <Main theme={theme} />
                <Footer />
            </div>
        </div>
    )
}
