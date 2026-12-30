<script lang="ts">
    import { onMount } from 'svelte';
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

    onMount(() => {
        loadKeys();
        syncVolume();
        const timer = setInterval(syncVolume, 1000);
        return () => clearInterval(timer);
    });

    function pressKey(index: number) {
        const key = keys[index];
        ActionsService.TestKey(index).catch((err) => console.error('test key failed:', err));
        key.down = true;
        setTimeout(() => (key.down = false), 150);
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
    <link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow:wght@400;500;600&display=swap" />
</svelte:head>

<div class="page" data-status={status}>
    <main>
        <header>
            <h1>Stream Deck</h1>
            <span class="status" role="status"><i></i>{statusText[status]}</span>
            <a class="link" href="#/settings">Settings</a>
        </header>

        <div class="layout">
            <section class="deck" aria-label="Your deck">
                <div class="dial">
                    <output>{muted ? 'Muted' : `${volume}%`}</output>
                    <svg
                        class="knob" viewBox="0 0 200 172" role="slider" tabindex="0"
                        aria-label="Volume" aria-valuemin="0" aria-valuemax="100" aria-valuenow={shown} aria-valuetext={muted ? 'Muted' : `${volume}%`}
                        onpointerdown={grab} onpointermove={turn} onpointerup={release} onpointercancel={release} onkeydown={nudge} onwheel={wheel}
                    >
                        {#each ticks as i}
                            <line x1="100" y1="7" x2="100" y2="19" transform="rotate({-135 + i * 9} 100 100)"
                                stroke={shown > 0 && (i / 30) * 100 <= shown ? '#f3b63f' : '#3f6771'} stroke-width="4.5" stroke-linecap="round" />
                        {/each}
                        <g transform="rotate({-135 + volume * 2.7} 100 100)">
                            <circle cx="100" cy="100" r="66" fill="#0a1f26" />
                            <circle cx="100" cy="100" r="61" fill="none" stroke="#5a747d" stroke-width="8" stroke-dasharray="5 4.58" />
                            <circle cx="100" cy="100" r="54" fill="#f1f0e8" />
                            <line x1="100" y1="54" x2="100" y2="76" stroke="#14333c" stroke-width="7" stroke-linecap="round" />
                        </g>
                    </svg>
                    <button type="button" class="quiet mute" aria-pressed={muted} onclick={toggleMute}>Mute</button>
                </div>
                <div class="keys">
                    {#each keys as key, i}
                        <div style={place(i)}>
                            <button
                                type="button"
                                class="key"
                                disabled={!key.enabled}
                                data-down={key.down}
                                aria-pressed={i === selected}
                                aria-label="Edit key {i + 1}, {key.name || 'no name'}"
                                style="--side:{caps[key.cap].side};--top:{caps[key.cap].top};--on:{caps[key.cap].ink}"
                                onclick={() => (selected = i)}
                            >
                                <span class="face">
                                    {key.name || `Key ${i + 1}`}
                                </span>
                            </button>
                            <p class="note">{describe(key)}</p>
                        </div>
                    {/each}
                </div>
            </section>

            <div>
                {#if current}
                <section>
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
                        <button type="button" class="quiet test" onclick={() => pressKey(selected)}>Test key</button>
                        <button type="button" class="quiet clear" onclick={clearKey}>Clear</button>
                    </div>
                </section>
                {/if}
            </div>
        </div>
    </main>
</div>

<style>
    :global(body) { margin: 0; }
    .page {
        color-scheme: light dark;
        --bg: light-dark(#e6ebe9, #122a31);
        --field: light-dark(#ffffff, #0c2027);
        --ink: light-dark(#14333c, #eef3f1);
        --soft: light-dark(#48626a, #a9bec2);
        --line: light-dark(#b3c2c1, #3b565e);
        --panel: light-dark(#17414c, #0b1e24);
        --panel-soft: #b4cbcf;
        --focus: light-dark(#17414c, #f3b63f);
        min-height: 100dvh; background: var(--bg); color: var(--ink); font: 16px/1.45 Barlow, 'Segoe UI', sans-serif;
    }
    .page, .page * { box-sizing: border-box; min-width: 0; }
    main { max-width: 1160px; margin: auto; padding: 18px clamp(16px, 3vw, 32px) 44px; }
    h1, h2, p { margin: 0; padding: 0; }
    h1, h2 { font-size: 21px; font-weight: 600; }
    button, input, select { font: inherit; color: inherit; }
    button { cursor: pointer; }
    input, select { width: 100%; height: 46px; padding: 0 13px; border: 1px solid var(--line); border-radius: 6px; background: var(--field); }
    :focus-visible { outline: 3px solid var(--focus); outline-offset: 3px; }

    header { display: flex; flex-wrap: wrap; align-items: center; gap: 8px 18px; margin-bottom: 22px; }
    .status { margin-left: auto; display: flex; align-items: center; gap: 9px; color: var(--soft); }
    .status i { width: 11px; height: 11px; border: 2px solid currentColor; border-radius: 50%; }
    [data-status='connecting'] .status i { border-color: #f3b63f; }
    [data-status='connected'] .status i { background: #3f9e63; border-color: #3f9e63; }
    [data-status='failed'] .status i { background: #d04a30; border-color: #d04a30; }
    .link, .quiet {
        display: flex; align-items: center; min-height: 44px; padding: 0 16px; border: 1px solid var(--line); border-radius: 6px;
        background: transparent; color: inherit; font-weight: 500; text-decoration: none;
    }
    .link:hover, .quiet:hover { border-color: currentColor; }

    .layout { display: grid; grid-template-columns: minmax(0, 1.15fr) minmax(0, 1fr); gap: clamp(28px, 4vw, 52px); align-items: start; }
    .deck { padding: clamp(18px, 2.6vw, 30px); border-radius: 22px; background: var(--panel); color: #eef3f1; --focus: #f3b63f; --line: #51757e; }
    .dial { display: grid; grid-template-columns: 1fr minmax(0, 210px) 1fr; gap: 12px; align-items: center; margin-bottom: 26px; }
    .keys { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 20px clamp(12px, 1.8vw, 20px); }
    .key { container-type: inline-size; display: block; width: 100%; aspect-ratio: 1; padding: 4% 7% 12%; border: 0; border-radius: 14px; background: var(--side); text-align: left; }
    .face {
        display: flex; flex-direction: column; justify-content: space-between; height: 100%; padding: 11%;
        border-radius: 10px; background: var(--top); color: var(--on); font-size: clamp(12px, 12cqw, 20px); font-weight: 600; line-height: 1.15; overflow-wrap: anywhere;
        transition: transform 0.07s;
    }
    .key[data-down='true'] .face, .key:active .face { transform: translateY(5px); }
    .key[aria-pressed='true'] { outline: 3px solid #eef3f1; outline-offset: 4px; }
    .key:disabled { opacity: 0.35; cursor: not-allowed; }
    .key:focus-visible { outline: 3px solid var(--focus); outline-offset: 4px; }
    .note { margin-top: 11px; font-size: 15px; color: var(--panel-soft); overflow-wrap: anywhere; }
    .knob { display: block; width: 100%; touch-action: none; cursor: grab; border-radius: 20px; }
    .knob:active { cursor: grabbing; }
    output { font-size: 28px; font-weight: 600; font-variant-numeric: tabular-nums; }
    .mute { justify-self: end; }
    .mute[aria-pressed='true'] { background: #f1f0e8; color: #14333c; }

    .form { display: grid; grid-template-columns: 90px minmax(0, 1fr); gap: 12px 16px; align-items: center; margin-top: 16px; }
    .form label { color: var(--soft); }
    .test, .clear { grid-column: 2; justify-self: start; }

    @media (max-width: 800px) {
        .layout { grid-template-columns: minmax(0, 1fr); }
    }
    @media (max-width: 560px) {
        .link { margin-left: auto; }
        .status { order: 1; width: 100%; }
        .dial { grid-template-columns: 1fr minmax(0, 150px) 1fr; gap: 8px; }
        output { font-size: 24px; }
        .face { padding: 7%; }
        .note { font-size: 14px; }
        .form { grid-template-columns: 74px minmax(0, 1fr); }
    }
    @media (prefers-reduced-motion: reduce) { .face { transition: none; } }
</style>
