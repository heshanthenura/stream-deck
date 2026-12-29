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
    <link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow:wght@400;500;600&display=swap" />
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
                <rect x="4" y="14" width="124" height="80" rx="8" fill="#0d2a32" stroke="#7fa0a7" stroke-width="4" />
                <path d="M66 96v18M40 116h52" stroke="#7fa0a7" stroke-width="4" stroke-linecap="round" />
                <path class="link" d="M142 58H252" />
                {#if connection.status === 'failed'}
                    <path d="M188 49l18 18M206 49l-18 18" stroke="#ff8f78" stroke-width="5" stroke-linecap="round" />
                {/if}
                <g class="deck">
                    <rect x="266" y="20" width="170" height="76" rx="13" fill="#0d2a32" stroke="#7fa0a7" stroke-width="4" />
                    <rect x="280" y="31" width="28" height="25" rx="5" fill="#d04a30" />
                    <rect x="314" y="31" width="28" height="25" rx="5" fill="#f1f0e8" />
                    <rect x="280" y="60" width="28" height="25" rx="5" fill="#f3b63f" />
                    <rect x="314" y="60" width="28" height="25" rx="5" fill="#8fc6e4" />
                    <circle cx="394" cy="58" r="23" fill="#5a747d" />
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
    :global(body) { margin: 0; }
    .page {
        color-scheme: light dark;
        --bg: light-dark(#e6ebe9, #122a31);
        --field: light-dark(#ffffff, #0c2027);
        --ink: light-dark(#14333c, #eef3f1);
        --soft: light-dark(#48626a, #a9bec2);
        --line: light-dark(#b3c2c1, #3b565e);
        --panel: light-dark(#17414c, #0b1e24);
        --focus: light-dark(#17414c, #f3b63f);
        --pad: clamp(24px, 4vw, 48px);
        min-height: 100dvh; background: var(--bg); color: var(--ink); font: 16px/1.45 Barlow, 'Segoe UI', sans-serif;
    }
    .page, .page * { box-sizing: border-box; min-width: 0; }
    main { max-width: 1160px; margin: auto; padding: 18px clamp(16px, 3vw, 32px) 44px; }
    h1, h2, p { margin: 0; }
    h1, h2 { font-size: 21px; font-weight: 600; }
    button, input { font: inherit; color: inherit; }
    :focus-visible { outline: 3px solid var(--focus); outline-offset: 3px; }

    header { display: flex; align-items: center; gap: 18px; margin-bottom: 22px; }
    .back {
        display: flex; align-items: center; gap: 6px; height: 44px; padding: 0 16px; border: 1px solid var(--line); border-radius: 6px;
        color: inherit; font-weight: 500; text-decoration: none;
    }
    .back:hover, .stop:hover { border-color: currentColor; }
    .back svg { width: 18px; height: 18px; margin-left: -4px; fill: none; stroke: currentColor; stroke-width: 2.2; stroke-linecap: round; stroke-linejoin: round; }

    .panel {
        display: grid; grid-template-columns: minmax(0, 1fr) minmax(0, 1.1fr); gap: clamp(20px, 3vw, 40px); align-items: center;
        padding: var(--pad); border-radius: 22px; background: var(--panel); color: #eef3f1;
    }
    .title { font-size: clamp(28px, 4vw, 42px); font-weight: 600; line-height: 1.1; }
    .detail { margin-top: 10px; max-width: 36ch; color: #b4cbcf; overflow-wrap: anywhere; }
    .picture { display: block; width: 100%; fill: none; }
    .link { stroke: #5f8189; stroke-width: 5; stroke-linecap: round; stroke-dasharray: 1 13.5; }
    .deck { opacity: 0.45; transition: opacity 0.3s; }
    [data-status='connecting'] .link { stroke: #f3b63f; animation: travel 0.5s linear infinite; }
    [data-status='connected'] .link { stroke: #f3b63f; stroke-dasharray: none; }
    [data-status='connected'] .deck { opacity: 1; }
    @keyframes travel { to { stroke-dashoffset: -14.5; } }

    form { max-width: 560px; margin: 34px 0 0 var(--pad); }
    .row { display: grid; grid-template-columns: minmax(0, 1fr) 130px; gap: 16px; margin-top: 16px; }
    .row label { display: block; margin-bottom: 6px; color: var(--soft); }
    .row input { width: 100%; height: 46px; padding: 0 13px; border: 1px solid var(--line); border-radius: 6px; background: var(--field); }
    .row input:disabled { background: transparent; color: var(--soft); }
    .row input[aria-invalid='true'] { border: 2px solid light-dark(#b23a22, #ff8f78); }
    .error { margin-top: 10px; color: light-dark(#a1301a, #ffa892); }
    .error:empty { display: none; }
    .check { display: flex; align-items: center; gap: 11px; min-height: 44px; margin: 12px 0 16px; cursor: pointer; }
    .check input { width: 20px; height: 20px; margin: 0; accent-color: light-dark(#17414c, #f3b63f); }

    .go, .stop { min-width: 150px; height: 52px; padding: 0 26px; font-weight: 600; cursor: pointer; }
    .go { padding-bottom: 6px; border: 0; border-radius: 8px; background: #f3b63f; color: #14333c; box-shadow: inset 0 -6px 0 #c1851a; }
    .go:active { transform: translateY(3px); box-shadow: inset 0 -3px 0 #c1851a; }
    .stop { border: 1px solid var(--line); border-radius: 6px; background: transparent; }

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
