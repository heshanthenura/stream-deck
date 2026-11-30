import { mount } from "svelte";
import App from "./App.svelte";
import "../public/style.css"; // Use './style.css' if you move style.css into src/

mount(App, { target: document.getElementById("app")! });
