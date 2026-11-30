<script>
  import Router, { link } from 'svelte-spa-router';
  import DeckPage from './pages/DeckPage.svelte';

  const routes = {
    '/': DeckPage,
  };
</script>


<Router {routes} />
