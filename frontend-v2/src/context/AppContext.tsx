import * as React from "react";
import { api } from "@/lib/api";
import { buildTagIndex, EMPTY_TAG_INDEX, type TagIndex } from "@/lib/tagRegistry";
import type { AppSettings } from "@/lib/types";

export type ConnectionStatus =
  | "connected"
  | "disconnected"
  | "error";

interface AppContextValue {
  mountPoint: string;
  settings: AppSettings;
  /** true when the backend was started with --use-clefid (history keyed by clefId). */
  useClefId: boolean;
  /** Raw ↔ display-name translation table from GET /api/tagMap. */
  tagIndex: TagIndex;
  status: ConnectionStatus;
}

const AppContext = React.createContext<AppContextValue | null>(null);

export function useApp(): AppContextValue {
  const ctx = React.useContext(AppContext);
  if (!ctx) throw new Error("useApp must be used within <AppProvider>");
  return ctx;
}

const HEARTBEAT_INTERVAL_MS = 60_000;

export function AppProvider({ children, settings }: { children: React.ReactNode; settings: AppSettings }) {
  const [tagIndex, setTagIndex] = React.useState<TagIndex>(EMPTY_TAG_INDEX);
  const [status, setStatus] = React.useState<ConnectionStatus>("connected");

  // AuthGate already loaded settings. The registry is optional.
  React.useEffect(() => {
    const controller = new AbortController();
    api.getTagRegistry(controller.signal).then(
      (registry) => setTagIndex(buildTagIndex(registry)),
      () => undefined,
    );
    return () => controller.abort();
  }, []);

  // Heartbeat once connected.
  React.useEffect(() => {
    const id = window.setInterval(async () => {
      try {
        const ok = await api.checkHealth();
        setStatus(ok ? "connected" : "error");
      } catch {
        setStatus("disconnected");
      }
    }, HEARTBEAT_INTERVAL_MS);
    return () => window.clearInterval(id);
  }, []);

  const value: AppContextValue = {
    mountPoint: settings.mountpoint,
    settings,
    useClefId: settings.clef_id,
    tagIndex,
    status,
  };

  return <AppContext.Provider value={value}>{children}</AppContext.Provider>;
}
