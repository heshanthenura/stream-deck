<script>
  import Router, { link } from 'svelte-spa-router';
  import DeckPage from './pages/DeckPage.svelte';
  import SettingsPage from './pages/SettingsPage.svelte';

  const routes = {
    '/': DeckPage,
    '/settings': SettingsPage,
  };
</script>


<Router {routes} />
