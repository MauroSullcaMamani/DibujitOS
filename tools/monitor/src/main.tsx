import { useEffect, useState } from "react";
import { createRoot } from "react-dom/client";
import "./style.css";

type Base = { seq: number; tick: number; cpu: number };
type Switch = Base & { type: "switch"; from: number; to: number };
type Wait = Base & { type: "wait"; from: number; to: number; active: boolean };
type Snapshot = Base & { type: "snapshot"; frames: number; free: number; dropped: number; ticks: number[]; edges: [number, number][] };
type Event = Switch | Wait | Snapshot;
type Batch = { events: Event[]; invalid: number; reset: boolean };

function Monitor() {
  const [events, setEvents] = useState<Event[]>([]);
  const [invalid, setInvalid] = useState(0);
  const [connected, setConnected] = useState(false);

  useEffect(() => {
    let socket: WebSocket;
    let retry = 0;
    let stopped = false;
    function connect() {
      const host = location.port === "5173" ? "127.0.0.1:8000" : location.host;
      socket = new WebSocket(`ws://${host}/ws`);
      socket.onopen = () => setConnected(true);
      socket.onmessage = (message) => {
        const data: Batch = JSON.parse(message.data);
        setInvalid(data.invalid);
        setEvents(previous => (data.reset ? data.events : [...previous, ...data.events]).slice(-512));
      };
      socket.onclose = () => {
        setConnected(false);
        if (!stopped) retry = window.setTimeout(connect, 1000);
      };
    }
    connect();
    return () => {
      stopped = true;
      window.clearTimeout(retry);
      socket.close();
    };
  }, []);

  const latest = events.findLast(event => event.type === "snapshot") as Snapshot | undefined;
  const switches = events.filter(event => event.type === "switch");
  const edges = latest?.edges ?? [];
  const end = latest?.tick ?? switches.at(-1)?.tick ?? 0;
  const start = Math.max(0, end - 120);
  const span = Math.max(1, end - start);

  return <>
    <header>
      <div><span>Observabilidad del kernel</span><h1>DibujitOS</h1></div>
      <p className={connected ? "connection active" : "connection"}>
        {connected ? "WebSocket conectado" : "Reconectando"}
      </p>
    </header>
    <section className="stats">
      <article><h2>CPU activas</h2><strong>{latest?.ticks.length ?? "—"}</strong></article>
      <article><h2>Marcos ocupados</h2><strong>{latest ? latest.frames - latest.free : "—"}</strong></article>
      <article><h2>Descartes del kernel</h2><strong>{latest?.dropped ?? "—"}</strong></article>
      <article><h2>Líneas inválidas</h2><strong>{invalid}</strong></article>
    </section>
    <section className="panel">
      <h2>Planificación por CPU</h2>
      <p>Intervalo en ticks {start}–{end}</p>
      {latest?.ticks.map((ticks, cpu) => {
        const rows = switches.filter(event => event.cpu === cpu);
        return <div className="cpu" key={cpu}>
          <div><b>CPU {cpu}</b><small>{ticks} ticks</small></div>
          <div className="timeline" aria-label={`Cambios de contexto en CPU ${cpu}`}>
            {rows.map((event, index) => {
              const until = Math.min(end, rows[index + 1]?.tick ?? end);
              const since = Math.max(start, event.tick);
              if (until <= since) return null;
              const left = (since - start) / span * 100;
              const width = (until - since) / span * 100;
              return <span key={event.seq} style={{
                left: `${left}%`, width: `${width}%`,
                background: event.to ? `hsl(${(event.to * 47 + 110) % 360} 49% 68%)` : "#38413d",
              }} title={`TID ${event.to} · tick ${since}–${until}`}/>;
            })}
          </div>
        </div>;
      })}
      {!latest && <p>Esperando snapshots de COM2.</p>}
    </section>
    <section className="panel">
      <h2>Grafo de espera</h2>
      {edges.length ? <ul>{edges.map(([from, to]) => <li key={from}>TID {from} → TID {to}</li>)}</ul>
        : <p>Sin aristas activas en el último snapshot.</p>}
    </section>
  </>;
}

createRoot(document.getElementById("root")!).render(<Monitor />);
