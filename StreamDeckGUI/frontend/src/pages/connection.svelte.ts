import { WebSocketService } from "../../bindings/streamdeckgui/internal/websocket";

type Status = "idle" | "connecting" | "connected" | "failed";

function load() {
  try {
    return JSON.parse(localStorage.getItem("deck") ?? "{}");
  } catch {
    return {};
  }
}

const saved = load();

export const connection = $state({
  status: "idle" as Status,
  ip: (saved.ip ?? "192.168.1.103") as string,
  port: (saved.port ?? "81") as string,
  autoConnect: (saved.autoConnect ?? true) as boolean,
});

let attempt = 0;
let started = false;

export function save() {
  const { ip, port, autoConnect } = connection;
  localStorage.setItem("deck", JSON.stringify({ ip, port, autoConnect }));
}

export async function connect() {
  const mine = ++attempt;
  connection.status = "connecting";
  try {
    await WebSocketService.Connect(connection.ip, connection.port);
    if (mine === attempt) {
      connection.status = "connected";
    } else if ((connection.status as Status) === "idle") {
      await WebSocketService.Disconnect();
    }
  } catch (err) {
    console.error("failed:", err);
    if (mine === attempt) connection.status = "failed";
  }
}

export async function disconnect() {
  attempt++;
  connection.status = "idle";
  try {
    await WebSocketService.Disconnect();
  } catch (err) {
    console.error("disconnect failed:", err);
  }
}

export function startAutoConnect() {
  if (started) return;
  started = true;
  if (connection.autoConnect) connect();
}
