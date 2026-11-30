<script lang="ts">
  import { onMount } from "svelte";
  import { AudioService } from "../../bindings/streamdeckgui/internal/audio";

  let volume = 50;
  let isMuted = false;

  onMount(async () => {
    try {
      volume = await AudioService.GetVolume();
    } catch (err) {
      console.error("Failed to get initial volume:", err);
    }
  });

  async function handleVolumeChange(event: Event) {
    const target = event.target as HTMLInputElement;
    volume = Number(target.value);
    try {
      await AudioService.SetVolume(volume);
      if (volume > 0 && isMuted) {
        isMuted = false;
      }
    } catch (err) {
      console.error("Failed to set volume:", err);
    }
  }

  async function handleToggleMute() {
    try {
      isMuted = await AudioService.ToggleMute();
    } catch (err) {
      console.error("Failed to toggle mute:", err);
    }
  }
</script>

<main class="min-h-screen bg-zinc-950 text-white flex items-center justify-center p-6">
  <div class="w-full max-w-xs bg-zinc-900 border border-zinc-800 rounded-2xl p-6 shadow-xl flex flex-col gap-5">

    <div class="flex items-center justify-between">
      <span class="text-sm font-semibold tracking-wider uppercase text-zinc-400">
        Master Audio
      </span>
      <span class="text-lg font-mono font-bold {isMuted ? 'text-red-400' : 'text-emerald-400'}">
        {isMuted ? "MUTED" : `${volume}%`}
      </span>
    </div>

    <div class="flex flex-col gap-2">
      <input
        type="range"
        min="0"
        max="100"
        value={volume}
        on:input={handleVolumeChange}
        class="w-full h-2 bg-zinc-800 rounded-lg appearance-none cursor-pointer accent-emerald-500"
      />
    </div>

    <button
      type="button"
      on:click={handleToggleMute}
      aria-pressed={isMuted}
      class="mute group relative w-full flex items-center gap-4 p-3 pr-4 rounded-2xl border text-left cursor-pointer
        transition-all duration-200 active:scale-[0.97]
        focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-emerald-400
        {isMuted
          ? 'bg-red-500/10 border-red-500/50 shadow-[0_0_28px_-6px_rgba(239,68,68,0.55)] hover:bg-red-500/15'
          : 'bg-zinc-800/80 border-zinc-700 hover:border-emerald-500/60 hover:shadow-[0_0_28px_-8px_rgba(16,185,129,0.6)]'}"
    >
      <!-- icon tile -->
      <span
        class="relative shrink-0 size-12 grid place-items-center rounded-xl transition-colors duration-200
          {isMuted
            ? 'bg-red-500 text-white'
            : 'bg-emerald-500/15 text-emerald-400 group-hover:bg-emerald-500 group-hover:text-zinc-950'}"
      >
        {#if isMuted}
          <span class="ping absolute inset-0 rounded-xl bg-red-500"></span>
        {/if}
        <svg viewBox="0 0 24 24" class="relative size-6 fill-none stroke-current" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
          <path d="M4 9v6h4l5 4V5L8 9z" fill="currentColor" fill-opacity="0.2" />
          {#if isMuted}
            <path class="draw" d="M17 9l5 6M22 9l-5 6" />
          {:else}
            <path class="wave w1" d="M16.5 8.5a5 5 0 0 1 0 7" />
            <path class="wave w2" d="M19 6a8.5 8.5 0 0 1 0 12" />
          {/if}
        </svg>
      </span>

      <!-- text -->
      <span class="flex-1 min-w-0 flex flex-col leading-tight">
        <span class="font-semibold text-[15px] {isMuted ? 'text-red-300' : 'text-zinc-100'}">
          {isMuted ? "Unmute audio" : "Mute audio"}
        </span>
        <span class="text-xs mt-0.5 {isMuted ? 'text-red-300/70' : 'text-zinc-500'}">
          {isMuted ? "Output is silenced" : "Output is live"}
        </span>
      </span>

      <!-- switch -->
      <span
        class="relative shrink-0 w-11 h-6 rounded-full transition-colors duration-200
          {isMuted ? 'bg-red-500' : 'bg-zinc-700'}"
        aria-hidden="true"
      >
        <span
          class="absolute top-0.5 left-0.5 size-5 rounded-full bg-white shadow transition-transform duration-200
            {isMuted ? 'translate-x-5' : ''}"
        ></span>
      </span>
    </button>

  </div>
</main>

<style>
  .wave {
    animation: pulse-wave 1.8s ease-in-out infinite;
  }
  .w2 {
    animation-delay: 0.25s;
  }
  @keyframes pulse-wave {
    0%, 100% { opacity: 0.25; }
    50% { opacity: 1; }
  }

  .draw {
    stroke-dasharray: 16;
    stroke-dashoffset: 16;
    animation: draw-x 0.25s ease-out forwards;
  }
  @keyframes draw-x {
    to { stroke-dashoffset: 0; }
  }

  .ping {
    animation: ping-ring 1.6s cubic-bezier(0, 0, 0.2, 1) infinite;
  }
  @keyframes ping-ring {
    0% { transform: scale(1); opacity: 0.5; }
    75%, 100% { transform: scale(1.5); opacity: 0; }
  }

  @media (prefers-reduced-motion: reduce) {
    .wave, .draw, .ping { animation: none; }
    .wave { opacity: 1; }
    .draw { stroke-dashoffset: 0; }
    .ping { display: none; }
  }
</style>
