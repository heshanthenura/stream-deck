<script lang="ts">
    import { onMount } from 'svelte';
    import { connection, connect, disconnect, save, startAutoConnect } from './connection.svelte';

    let error = $state('');
    let bad = $state('');

    const busy = $derived(connection.status === 'connecting' || connection.status === 'connected');
    const at = $derived(`${connection.ip}:${connection.port}`);

    onMount(startAutoConnect);

    function submit(e: SubmitEvent) {
        e.preventDefault();
        if (busy) {
            disconnect();
            return;
        }

        const ip = connection.ip.trim();
        const port = connection.port.trim();
        const okIp = /^(\d{1,3}\.){3}\d{1,3}$/.test(ip) && ip.split('.').every((n) => Number(n) <= 255);
        const okPort = /^\d+$/.test(port) && Number(port) >= 1 && Number(port) <= 65535;

        bad = '';
        error = '';
        if (!okIp) {
            bad = 'ip';
            error = 'Enter an IP like 192.168.1.103.';
            return;
        }
        if (!okPort) {
            bad = 'port';
            error = 'Enter a port from 1 to 65535.';
            return;
        }

        connection.ip = ip;
        connection.port = port;
        save();
        connect();
    }
</script>

<svelte:head>
    <link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow:wght@400;500;600&family=Chakra+Petch:wght@500;600;700&display=swap" />
</svelte:head>

<div class="page" data-status={connection.status}>
    <main>
        <header>
            <a class="back" href="#/">
                <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M15 5l-7 7 7 7" /></svg>Back
            </a>
            <h1>Settings</h1>
        </header>

        <section class="panel">
            <div role="status">
                {#if connection.status === 'connecting'}
                    <p class="title">Connecting</p>
                    <p class="detail">Looking for the deck at {at}</p>
                {:else if connection.status === 'connected'}
                    <p class="title">Connected</p>
                    <p class="detail">Your deck is ready at {at}</p>
                {:else if connection.status === 'failed'}
                    <p class="title">Could not connect</p>
                    <p class="detail">No answer from {at}. Check the deck is on and on the same WiFi as this PC.</p>
                {:else}
                    <p class="title">Not connected</p>
                    <p class="detail">Enter the address your deck prints when it starts.</p>
                {/if}
            </div>
            <svg class="picture" viewBox="0 0 440 130" aria-hidden="true">
                <defs>
                    <linearGradient id="wire" x1="0" y1="0" x2="1" y2="0">
                        <stop offset="0" stop-color="#b46bff" />
                        <stop offset="1" stop-color="#ff8aa1" />
                    </linearGradient>
                </defs>
                <rect x="4" y="14" width="124" height="80" rx="10" fill="#14161d" stroke="#555c72" stroke-width="3" />
                <path d="M66 96v18M40 116h52" stroke="#555c72" stroke-width="4" stroke-linecap="round" />
                <path class="link" d="M142 58H252" />
                {#if connection.status === 'failed'}
                    <path d="M188 49l18 18M206 49l-18 18" stroke="#ff8aa1" stroke-width="5" stroke-linecap="round" />
                {/if}
                <g class="deck">
                    <rect x="266" y="20" width="170" height="76" rx="14" fill="#1c1f2a" stroke="#555c72" stroke-width="3" />
                    <rect x="280" y="31" width="28" height="25" rx="6" fill="#303546" /><rect x="284" y="34" width="20" height="3" rx="1.5" fill="#d04a30" />
                    <rect x="314" y="31" width="28" height="25" rx="6" fill="#303546" /><rect x="318" y="34" width="20" height="3" rx="1.5" fill="#f1f0e8" />
                    <rect x="280" y="60" width="28" height="25" rx="6" fill="#303546" /><rect x="284" y="63" width="20" height="3" rx="1.5" fill="#f3b63f" />
                    <rect x="314" y="60" width="28" height="25" rx="6" fill="#303546" /><rect x="318" y="63" width="20" height="3" rx="1.5" fill="#8fc6e4" />
                    <circle cx="394" cy="58" r="23" fill="#303546" stroke="#b46bff" stroke-opacity="0.6" stroke-width="2" />
                    <path d="M394 41v10" stroke="#fff" stroke-width="4" stroke-linecap="round" />
                </g>
            </svg>
        </section>

        <form onsubmit={submit}>
            <h2>Deck address</h2>
            <div class="row">
                <div>
                    <label for="ip">WebSocket IP</label>
                    <input id="ip" bind:value={connection.ip} disabled={busy} aria-invalid={bad === 'ip'} aria-describedby="err" autocomplete="off" spellcheck="false" />
                </div>
                <div>
                    <label for="port">Port</label>
                    <input id="port" bind:value={connection.port} disabled={busy} aria-invalid={bad === 'port'} aria-describedby="err" inputmode="numeric" autocomplete="off" />
                </div>
            </div>
            <p id="err" class="error" role="alert">{error}</p>
            <label class="check">
                <input type="checkbox" bind:checked={connection.autoConnect} onchange={save} />
                Connect when the app starts
            </label>
            {#if busy}
                <button class="stop">{connection.status === 'connecting' ? 'Cancel' : 'Disconnect'}</button>
            {:else}
                <button class="go">Connect</button>
            {/if}
        </form>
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
        --pad: clamp(24px, 4vw, 48px);
        min-height: 100dvh; color: var(--ink); font: 16px/1.45 Barlow, 'Segoe UI', sans-serif;
        background: radial-gradient(90% 60% at 50% 0%, #3b2a6b 0%, #23233f 48%, #181a2b 100%) fixed;
    }
    .page, .page * { box-sizing: border-box; min-width: 0; }
    main { max-width: 1120px; margin: auto; padding: 22px clamp(16px, 3vw, 32px) 48px; }
    h1, h2, p { margin: 0; }
    h1, h2 { font-family: 'Chakra Petch', Barlow, sans-serif; font-weight: 700; letter-spacing: 0.01em; }
    h1 { font-size: 24px; }
    h2 { font-size: 20px; }
    button, input { font: inherit; color: inherit; }
    :focus-visible { outline: 3px solid var(--focus); outline-offset: 3px; }

    header { display: flex; align-items: center; gap: 18px; margin-bottom: 26px; }
    .back {
        display: flex; align-items: center; gap: 6px; height: 44px; padding: 0 18px; border: 1px solid var(--line); border-radius: 999px;
        color: inherit; font-weight: 500; text-decoration: none;
    }
    .back:hover, .stop:hover { border-color: var(--orchid); }
    .back svg { width: 18px; height: 18px; margin-left: -4px; fill: none; stroke: currentColor; stroke-width: 2.2; stroke-linecap: round; stroke-linejoin: round; }

    .panel {
        display: grid; grid-template-columns: minmax(0, 1fr) minmax(0, 1.1fr); gap: clamp(20px, 3vw, 40px); align-items: center;
        padding: var(--pad); border-radius: 26px; color: #e9ecf5;
        background: radial-gradient(70% 90% at 70% 40%, #33265a 0%, #1a1c27 60%, #14161d 100%);
        box-shadow: 0 30px 50px -28px rgb(60 30 140 / 0.55), inset 0 0 0 1px #2d3243;
    }
    .title { font: 700 clamp(28px, 4vw, 40px)/1.1 'Chakra Petch', sans-serif; text-shadow: 0 0 22px rgb(180 107 255 / 0.5); }
    .detail { margin-top: 10px; max-width: 36ch; color: #aeb4c8; overflow-wrap: anywhere; }
    .picture { display: block; width: 100%; fill: none; }
    .link { stroke: #4a5068; stroke-width: 5; stroke-linecap: round; stroke-dasharray: 1 13.5; }
    .deck { opacity: 0.45; transition: opacity 0.3s; }
    [data-status='connecting'] .link { stroke: var(--coral); animation: travel 0.5s linear infinite; }
    [data-status='connected'] .link { stroke: url(#wire); stroke-dasharray: none; filter: drop-shadow(0 0 5px rgb(180 107 255 / 0.9)); }
    [data-status='connected'] .deck { opacity: 1; }
    @keyframes travel { to { stroke-dashoffset: -14.5; } }

    form { max-width: 560px; margin: 34px 0 0 var(--pad); }
    .row { display: grid; grid-template-columns: minmax(0, 1fr) 130px; gap: 16px; margin-top: 16px; }
    .row label { display: block; margin-bottom: 6px; color: var(--soft); }
    .row input {
        width: 100%; height: 46px; padding: 0 14px; border: 1px solid var(--line); border-radius: 10px; background: var(--well);
        box-shadow: inset 0 2px 5px rgb(0 0 0 / 0.45);
    }
    .row input:disabled { background: transparent; color: var(--soft); box-shadow: none; }
    .row input[aria-invalid='true'] { border: 2px solid #e5484d; }
    .error { margin-top: 10px; color: #ff9aa2; }
    .error:empty { display: none; }
    .check { display: flex; align-items: center; gap: 11px; min-height: 44px; margin: 12px 0 16px; cursor: pointer; }
    .check input { width: 20px; height: 20px; margin: 0; accent-color: #7c3aed; }

    .go, .stop { min-width: 150px; height: 50px; padding: 0 26px; font-weight: 600; cursor: pointer; border-radius: 999px; }
    .go { border: 0; color: #1a0f2b; background: linear-gradient(135deg, var(--orchid), var(--coral)); box-shadow: 0 10px 24px -10px rgb(180 107 255 / 0.95); }
    .go:active { transform: translateY(2px); }
    .stop { border: 1px solid var(--line); background: rgb(255 255 255 / 0.06); }

    @media (max-width: 600px) {
        .panel { grid-template-columns: minmax(0, 1fr); }
        .picture { max-width: 380px; }
        form { max-width: none; margin-left: 0; }
        .row { grid-template-columns: minmax(0, 1fr) 96px; gap: 12px; }
        .go, .stop { width: 100%; }
    }
    @media (max-height: 560px) and (min-width: 601px) {
        header { margin-bottom: 14px; }
        .panel { padding-block: 18px; }
        .picture { max-height: 110px; }
        form { margin-top: 20px; }
    }
    @media (prefers-reduced-motion: reduce) {
        .link, .deck { animation: none !important; transition: none; }
    }
</style>
