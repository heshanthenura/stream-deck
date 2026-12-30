<script lang="ts">
    import { onMount } from 'svelte';
    import { Events } from '@wailsio/runtime';
    import { Actions as ActionsService } from '../../bindings/streamdeckgui/internal/actions';
    import { AudioService } from '../../bindings/streamdeckgui/internal/audio';
    import { ConfigService } from '../../bindings/streamdeckgui/internal/config';
    import { connection } from './connection.svelte';

    type Status = 'idle' | 'connecting' | 'connected' | 'failed';
    type Action = '' | 'mute' | 'app' | 'keys' | 'fkey' | 'play' | 'mic';

    const caps = {
        Tomato: { side: '#a93620', top: '#d04a30', ink: '#ffffff' },
        Chalk: { side: '#c3c2b8', top: '#f1f0e8', ink: '#14333c' },
        Marigold: { side: '#c1851a', top: '#f3b63f', ink: '#14333c' },
        Sky: { side: '#5a94b6', top: '#8fc6e4', ink: '#14333c' },
        Slate: { side: '#3f565e', top: '#5a747d', ink: '#ffffff' },
        Mint: { side: '#5a9a76', top: '#8fd0a9', ink: '#14333c' },
    };
    type CapName = keyof typeof caps;

    type Key = { name: string; action: Action; value: string; cap: CapName; enabled: boolean; down: boolean };

    const positions = [[1, 2], [2, 2], [3, 2], [2, 1], [1, 1], [3, 1]];

    function place(i: number) {
        const [column, row] = positions[i] ?? [1, 3];
        return `grid-column: ${column}; grid-row: ${row}`;
    }

    const statusText = { idle: 'Not connected', connecting: 'Connecting', connected: 'Connected', failed: 'Could not connect' };
    const functionKeys = Array.from({ length: 24 }, (_, i) => `F${i + 1}`);
    const ticks = Array.from({ length: 31 }, (_, i) => i);

    let keys = $state<Key[]>([]);
    let lastSaved = '';
    let saveTimer: ReturnType<typeof setTimeout>;

    function plain(list: Key[]) {
        return list.map(({ name, action, value, cap, enabled }) => ({ name, action, value, cap, enabled }));
    }

    async function loadKeys() {
        try {
            const loaded = await ConfigService.GetKeys();
            keys = loaded.map((k) => ({ ...k, action: k.action as Action, cap: k.cap as CapName, down: false }));
            lastSaved = JSON.stringify(plain(keys));
        } catch (err) {
            console.error('load keys failed:', err);
        }
    }

    $effect(() => {
        const data = JSON.stringify(plain(keys));
        if (!lastSaved || data === lastSaved) return;
        clearTimeout(saveTimer);
        saveTimer = setTimeout(async () => {
            try {
                await ConfigService.SaveKeys(JSON.parse(data));
                lastSaved = data;
            } catch (err) {
                console.error('save keys failed:', err);
            }
        }, 300);
    });
    const status = $derived(connection.status as Status);
    let selected = $state(0);
    let volume = $state(64);
    let muted = $state(false);

    const current = $derived(keys[selected]);
    const shown = $derived(muted ? 0 : volume);

    function setVolume(value: number) {
        const next = Math.max(0, Math.min(100, Math.round(value)));
        muted = false;
        if (next === volume) return;
        volume = next;
        AudioService.SetVolume(next).catch((err) => console.error('set volume failed:', err));
    }

    function toggleMute() {
        AudioService.ToggleMute()
            .then((m) => (muted = m))
            .catch((err) => console.error('toggle mute failed:', err));
    }

    async function syncVolume() {
        if (last !== null) return;
        try {
            volume = await AudioService.GetVolume();
            muted = await AudioService.GetMuted();
        } catch (err) {
            console.error('get volume failed:', err);
        }
    }

    const deckWidth = 560;
    const minScale = 0.55;
    let stage: HTMLElement;
    let deckEl: HTMLElement;
    let scale = $state(1);
    let naturalHeight = $state(800);

    function fit() {
        naturalHeight = deckEl.offsetHeight;
        scale = Math.max(minScale, Math.min(1, stage.clientWidth / deckWidth, stage.clientHeight / naturalHeight));
    }

    onMount(() => {
        loadKeys();
        syncVolume();
        const timer = setInterval(syncVolume, 1000);
        const offVolume = Events.On('volume', (e) => {
            if (last === null) volume = e.data as number;
        });
        const offMuted = Events.On('muted', (e) => (muted = e.data as boolean));
        const observer = new ResizeObserver(fit);
        observer.observe(stage);
        observer.observe(deckEl);
        fit();
        return () => {
            clearInterval(timer);
            offVolume();
            offMuted();
            observer.disconnect();
        };
    });

    function pressKey(index: number) {
        const key = keys[index];
        ActionsService.TestKey(index).catch((err) => console.error('test key failed:', err));
        key.down = true;
        setTimeout(() => (key.down = false), 150);
    }

    let dlg: HTMLDialogElement;

    function edit(index: number) {
        selected = index;
        dlg.showModal();
    }

    function backdrop(e: MouseEvent) {
        if (e.target === dlg) dlg.close();
    }

    function clearKey() {
        current.name = '';
        current.action = '';
        current.value = '';
    }

    function describe(key: Key) {
        if (!key.enabled) return 'Disabled';
        if (key.action === '') return 'No action';
        if (key.action === 'mute') return 'Mutes the volume';
        if (key.action === 'app') return key.value ? `Opens ${key.value}` : 'No app yet';
        if (key.action === 'keys') return key.value || 'No shortcut yet';
        if (key.action === 'fkey') return `Presses ${key.value}`;
        if (key.action === 'play') return 'Plays or pauses';
        return 'Mutes the microphone';
    }

    function changeAction(e: Event & {currentTarget: HTMLSelectElement}) {
        current.action = e.currentTarget.value as Action;
        current.value = current.action === 'fkey' ? 'F13' : '';
    }

    function recordShortcut(e: KeyboardEvent) {
        if (e.key === 'Tab') return;
        e.preventDefault();
        if (['Control', 'Shift', 'Alt', 'Meta'].includes(e.key)) return;
        const main = e.key === ' ' ? 'Space' : e.key.length === 1 ? e.key.toUpperCase() : e.key;
        current.value = [e.ctrlKey && 'Ctrl', e.metaKey && 'Win', e.altKey && 'Alt', e.shiftKey && 'Shift', main].filter(Boolean).join(' + ');
    }
    let last: number | null = null;
    let raw = 0;
    function angle(e: PointerEvent & {currentTarget: SVGElement}) {
        const r = e.currentTarget.getBoundingClientRect();
        return (Math.atan2(e.clientY - r.top - r.width / 2, e.clientX - r.left - r.width / 2) * 180) / Math.PI;
    }
    function grab(e: PointerEvent & {currentTarget: SVGElement}) {
        last = angle(e);
        raw = volume;
        e.currentTarget.setPointerCapture(e.pointerId);
    }
    function turn(e: PointerEvent & {currentTarget: SVGElement}) {
        if (last === null) return;
        const a = angle(e);
        const d = ((a - last + 540) % 360) - 180;
        last = a;
        raw = Math.max(0, Math.min(100, raw + d / 2.7));
        if (d) setVolume(raw);
    }
    function release() {
        last = null;
    }
    function nudge(e: KeyboardEvent) {
        const to = ({ArrowUp: volume + 2, ArrowRight: volume + 2, ArrowDown: volume - 2, ArrowLeft: volume - 2, Home: 0, End: 100} as Record<string, number>)[e.key];
        if (to === undefined) return;
        e.preventDefault();
        setVolume(to);
    }
    function wheel(e: WheelEvent) {
        e.preventDefault();
        setVolume(volume - Math.sign(e.deltaY) * 2);
    }
</script>

<svelte:head>
    <link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow:wght@400;500;600&family=Chakra+Petch:wght@500;600;700&display=swap" />
</svelte:head>

<div class="page" data-status={status}>
    <main>
        <header>
            <span class="status" role="status"><i></i>{statusText[status]}</span>
            <a class="link" href="#/settings">Settings</a>
        </header>

        <div class="layout" bind:this={stage}>
            <div class="fit" style="width: {deckWidth * scale}px; height: {naturalHeight * scale}px">
            <section class="deck" bind:this={deckEl} style="transform: scale({scale})" aria-label="Your deck">
                <div class="screen">
                    <svg
                        class="knob" viewBox="0 0 200 200" role="slider" tabindex="0"
                        aria-label="Volume" aria-valuemin="0" aria-valuemax="100" aria-valuenow={shown} aria-valuetext={muted ? 'Muted' : `${volume}%`}
                        onpointerdown={grab} onpointermove={turn} onpointerup={release} onpointercancel={release} onkeydown={nudge} onwheel={wheel}
                    >
                        <defs>
                            <linearGradient id="arc" x1="0" y1="1" x2="1" y2="0">
                                <stop offset="0" stop-color="#b46bff" />
                                <stop offset="1" stop-color="#ff8aa1" />
                            </linearGradient>
                            <radialGradient id="body" cx="0.4" cy="0.3" r="0.85">
                                <stop offset="0" stop-color="#454b5e" />
                                <stop offset="1" stop-color="#14161d" />
                            </radialGradient>
                            <radialGradient id="orb" cx="0.36" cy="0.3" r="0.85">
                                <stop offset="0" stop-color="#ffd9e2" />
                                <stop offset="0.35" stop-color="#ff8aa1" />
                                <stop offset="0.72" stop-color="#8b4bd8" />
                                <stop offset="1" stop-color="#26123f" />
                            </radialGradient>
                            <filter id="glow" x="-25%" y="-25%" width="150%" height="150%">
                                <feGaussianBlur stdDeviation="3" result="blur" />
                                <feMerge><feMergeNode in="blur" /><feMergeNode in="SourceGraphic" /></feMerge>
                            </filter>
                        </defs>

                        {#each ticks as i}
                            <line x1="100" y1="3" x2="100" y2="11" transform="rotate({-135 + i * 9} 100 100)"
                                stroke={shown > 0 && (i / 30) * 100 <= shown ? '#d58cff' : '#343949'} stroke-width="2.6" stroke-linecap="round" />
                        {/each}

                        <circle cx="100" cy="100" r="73" fill="none" stroke="#b46bff" stroke-opacity="0.22" stroke-width="1" />
                        <path d="M 40.6 159.4 A 84 84 0 1 1 159.4 159.4" fill="none" stroke="#262a37" stroke-width="7" stroke-linecap="round" />
                        <path
                            d="M 40.6 159.4 A 84 84 0 1 1 159.4 159.4" pathLength="100" fill="none" stroke="url(#arc)" stroke-width="7" stroke-linecap="round"
                            stroke-dasharray="{shown} 100" opacity={shown > 0 ? 1 : 0} filter="url(#glow)"
                        />

                        <circle cx="100" cy="100" r="66" fill="url(#body)" stroke="#555c72" stroke-width="0.8" />
                        <circle cx="100" cy="100" r="62" fill="none" stroke="#0b0c10" stroke-opacity="0.55" stroke-width="3" stroke-dasharray="2 3.1" />
                        <circle cx="100" cy="100" r="44" fill="url(#orb)" opacity={muted ? 0.35 : 1} />
                        <circle cx="100" cy="100" r="44" fill="none" stroke="#ffffff" stroke-opacity="0.18" stroke-width="1" />
                        <g transform="rotate({-135 + volume * 2.7} 100 100)">
                            <line x1="100" y1="38" x2="100" y2="50" stroke="#ffffff" stroke-width="4" stroke-linecap="round" filter="url(#glow)" />
                        </g>
                    </svg>

                    <div class="readout">
                        <output class:muted>{muted ? 'Muted' : volume}{#if !muted}<small>%</small>{/if}</output>
                        <button type="button" class="mute" aria-pressed={muted} onclick={toggleMute}>Mute</button>
                    </div>
                </div>

                <div class="keys">
                    {#each keys as key, i}
                        <div style={place(i)}>
                            <button
                                type="button"
                                class="pad"
                                disabled={!key.enabled}
                                data-down={key.down}
                                aria-pressed={i === selected}
                                aria-label="Edit key {i + 1}, {key.name || 'no name'}"
                                style="--top:{caps[key.cap].top}"
                                onclick={() => edit(i)}
                            >
                                <span class="label">{key.name || `Key ${i + 1}`}</span>
                            </button>
                            <p class="note">{describe(key)}</p>
                        </div>
                    {/each}
                </div>
            </section>
            </div>

            <dialog bind:this={dlg} class="editor" aria-label="Edit key {selected + 1}" onclick={backdrop}>
                {#if current}
                <div class="sheet">
                    <h2>Key {selected + 1}</h2>
                    <div class="form">
                        <label for="name">Name</label>
                        <input id="name" maxlength="18" autocomplete="off" bind:value={current.name} />
                        <label for="action">Action</label>
                        <select id="action" value={current.action} onchange={changeAction}>
                            <option value="">None</option>
                            <option value="mute">Mute the volume</option>
                            <option value="app">Open an app</option>
                            <option value="keys">Press a shortcut</option>
                            <option value="fkey">Press a function key</option>
                            <option value="play">Play or pause</option>
                            <option value="mic">Mute the microphone</option>
                        </select>
                        {#if current.action === 'app'}
                            <label for="value">App</label>
                            <input id="value" placeholder="App name or path" autocomplete="off" bind:value={current.value} />
                        {:else if current.action === 'keys'}
                            <label for="shortcut">Shortcut</label>
                            <input id="shortcut" readonly placeholder="Click here, then press the keys" value={current.value} onkeydown={recordShortcut} />
                        {:else if current.action === 'fkey'}
                            <label for="fkey">Key</label>
                            <select id="fkey" bind:value={current.value}>
                                {#each functionKeys as name}
                                    <option value={name}>{name}</option>
                                {/each}
                            </select>
                        {/if}
                        <div class="actions">
                            <button type="button" class="go" onclick={() => pressKey(selected)}>Test key</button>
                            <button type="button" class="quiet" onclick={clearKey}>Clear</button>
                            <button type="button" class="quiet done" onclick={() => dlg.close()}>Done</button>
                        </div>
                    </div>
                </div>
                {/if}
            </dialog>
        </div>
    </main>
</div>

<style>
    :global(body) { margin: 0; background: #181a2b; }
    .page {
        --ink: #eceffa;
        --soft: #a3aac0;
        --line: #3a3f58;
        --well: #14161f;
        --orchid: #b46bff;
        --coral: #ff8aa1;
        --focus: #c9a2ff;
        min-height: 100dvh; color: var(--ink); font: 16px/1.45 Barlow, 'Segoe UI', sans-serif;
        background: radial-gradient(90% 60% at 50% 0%, #3b2a6b 0%, #23233f 48%, #181a2b 100%) fixed;
    }
    .page, .page * { box-sizing: border-box; min-width: 0; }
    main { display: flex; flex-direction: column; height: 100dvh; padding: 18px clamp(16px, 3vw, 32px) 20px; }
    h2, p { margin: 0; padding: 0; }
    h2 { font: 700 20px 'Chakra Petch', Barlow, sans-serif; letter-spacing: 0.01em; }
    button, input, select { font: inherit; color: inherit; }
    button { cursor: pointer; }
    :focus-visible { outline: 3px solid var(--focus); outline-offset: 3px; }

    header { display: flex; flex: none; align-items: center; justify-content: space-between; gap: 8px 18px; margin-bottom: 14px; }
    .status { display: flex; align-items: center; gap: 9px; color: var(--soft); }
    .status i { width: 10px; height: 10px; border-radius: 50%; border: 2px solid #aab0c0; }
    [data-status='connecting'] .status i { border-color: #f0a93b; background: #f0a93b; animation: pulse 1s ease-in-out infinite; }
    [data-status='connected'] .status i { border-color: #25c28a; background: #25c28a; box-shadow: 0 0 10px 2px rgb(37 194 138 / 0.55); }
    [data-status='failed'] .status i { border-color: #e5484d; background: #e5484d; }
    @keyframes pulse { 50% { opacity: 0.35; } }

    .link, .quiet {
        display: flex; align-items: center; min-height: 44px; padding: 0 18px; border: 1px solid var(--line); border-radius: 999px;
        background: rgb(255 255 255 / 0.06); color: inherit; font-weight: 500; text-decoration: none;
    }
    .link:hover, .quiet:hover { border-color: var(--orchid); }

    .layout { display: flex; flex: 1; min-height: 0; overflow: auto; }
    .fit { margin: auto; flex: none; }

    .deck {
        width: 560px; transform-origin: top left; padding: clamp(12px, 1.8vw, 18px); border-radius: 26px; color: #e9ecf5;
        background: linear-gradient(180deg, #232735, #161820);
        box-shadow: 0 30px 50px -28px rgb(60 30 140 / 0.55), inset 0 1px 0 rgb(255 255 255 / 0.1);
    }
    .screen {
        display: grid; justify-items: center; gap: 4px; padding: clamp(18px, 3vw, 30px) clamp(14px, 2vw, 24px) 20px; border-radius: 18px;
        background: radial-gradient(70% 62% at 50% 36%, #33265a 0%, #1a1c27 62%, #14161d 100%);
        box-shadow: inset 0 3px 14px rgb(0 0 0 / 0.65), inset 0 0 0 1px #2d3243;
    }
    .knob { display: block; width: min(100%, 300px); touch-action: none; cursor: grab; border-radius: 50%; }
    .knob:active { cursor: grabbing; }
    .knob:focus-visible { outline-offset: 6px; }
    .readout { display: flex; align-items: center; justify-content: space-between; width: min(100%, 300px); }
    output { font: 600 46px/1 'Chakra Petch', sans-serif; font-variant-numeric: tabular-nums; text-shadow: 0 0 18px rgb(180 107 255 / 0.65); }
    output small { margin-left: 3px; font-size: 20px; color: #b9a2e6; }
    output.muted { font-size: 30px; color: #8b91a6; text-shadow: none; }
    .mute {
        min-height: 40px; padding: 0 20px; border: 1px solid #4a5068; border-radius: 999px; background: #1f2230; color: #e9ecf5; font-weight: 500;
    }
    .mute:hover { border-color: var(--orchid); }
    .mute[aria-pressed='true'] { background: linear-gradient(135deg, var(--orchid), var(--coral)); border-color: transparent; color: #1a0f2b; box-shadow: 0 0 18px rgb(255 138 161 / 0.5); }

    .keys {
        display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 18px clamp(12px, 1.8vw, 20px);
        margin-top: 14px; padding: clamp(16px, 2.4vw, 24px); border-radius: 18px; background: #111319;
        box-shadow: inset 0 3px 12px rgb(0 0 0 / 0.7), inset 0 0 0 1px #262a38;
    }
    .pad {
        container-type: inline-size; position: relative; display: block; width: 100%; aspect-ratio: 1; padding: 0; border: 0; border-radius: 16px; text-align: left; color: #e9ecf5;
        background: linear-gradient(160deg, #303546 0%, #1c1f2a 100%);
        box-shadow: inset 0 1px 0 rgb(255 255 255 / 0.14), inset 0 -4px 0 rgb(0 0 0 / 0.45), 0 8px 14px -8px rgb(0 0 0 / 0.9);
        transition: transform 0.07s, box-shadow 0.15s;
    }
    .pad::before {
        content: ''; position: absolute; top: 12%; left: 14%; right: 14%; height: 5px; border-radius: 3px;
        background: var(--top); box-shadow: 0 0 14px 2px var(--top);
    }
    .label {
        position: absolute; left: 14%; right: 10%; bottom: 14%;
        font: 600 clamp(12px, 11cqw, 18px)/1.15 'Chakra Petch', sans-serif; overflow-wrap: anywhere;
    }
    .pad[data-down='true'], .pad:active:not(:disabled) {
        transform: translateY(3px);
        box-shadow: inset 0 1px 0 rgb(255 255 255 / 0.1), inset 0 -1px 0 rgb(0 0 0 / 0.45), 0 3px 6px -4px rgb(0 0 0 / 0.9);
    }
    .pad[data-down='true']::before { box-shadow: 0 0 26px 6px var(--top); }
    .pad[aria-pressed='true'] { outline: 2px solid var(--top); outline-offset: 5px; }
    .pad:disabled { opacity: 0.35; cursor: not-allowed; }
    .pad:disabled::before { background: #5b6173; box-shadow: none; }
    .pad:focus-visible { outline: 3px solid #fff; outline-offset: 5px; }
    .note { margin-top: 10px; font-size: 14px; color: #a3aac0; overflow-wrap: anywhere; }

    dialog.editor {
        width: min(440px, calc(100vw - 32px)); max-height: calc(100dvh - 32px); overflow: auto; padding: 26px; border: 1px solid var(--line); border-radius: 24px;
        background: #1d2030; color: var(--ink); box-shadow: 0 40px 80px -24px rgb(0 0 0 / 0.75);
    }
    dialog.editor::backdrop { background: rgb(10 10 25 / 0.62); backdrop-filter: blur(4px); }
    .done { margin-left: auto; }
    .form { display: grid; grid-template-columns: 90px minmax(0, 1fr); gap: 14px 16px; align-items: center; margin-top: 18px; }
    .form label { color: var(--soft); }
    input, select {
        width: 100%; height: 46px; padding: 0 14px; border: 1px solid var(--line); border-radius: 10px; background: var(--well);
        box-shadow: inset 0 2px 5px rgb(0 0 0 / 0.45);
    }
    input:focus-visible, select:focus-visible { outline-offset: 1px; border-color: var(--focus); }
    .actions { grid-column: 2; display: flex; flex-wrap: wrap; gap: 10px; margin-top: 4px; }
    .go {
        min-height: 44px; padding: 0 22px; border: 0; border-radius: 999px; font-weight: 600; color: #1a0f2b;
        background: linear-gradient(135deg, var(--orchid), var(--coral)); box-shadow: 0 8px 20px -8px rgb(180 107 255 / 0.9);
    }
    .go:active { transform: translateY(2px); }

    @media (max-width: 560px) {
        .form { grid-template-columns: 74px minmax(0, 1fr); }
    }
    @media (prefers-reduced-motion: reduce) {
        .pad { transition: none; }
        [data-status='connecting'] .status i { animation: none; }
    }
</style>
