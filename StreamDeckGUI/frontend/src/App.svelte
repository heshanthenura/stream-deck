<script>
  import { onMount } from 'svelte';
  import Router from 'svelte-spa-router';
  import { startAutoConnect } from './pages/connection.svelte';
  import DeckPage from './pages/DeckPage.svelte';
  import SettingsPage from './pages/SettingsPage.svelte';

  onMount(startAutoConnect);

  const routes = {
    '/': DeckPage,
    '/settings': SettingsPage,
  };
</script>


<Router {routes} />
