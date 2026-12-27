import * as React from "react";
import { api } from "@/lib/api";
import { buildTagIndex, EMPTY_TAG_INDEX, type TagIndex } from "@/lib/tagRegistry";
import type { AppSettings } from "@/lib/types";

interface AppContextValue {
  mountPoint: string;
  settings: AppSettings;
  /** true when the backend was started with --use-clefid (history keyed by clefId). */
  useClefId: boolean;
  /** Raw ↔ display-name translation table from GET /api/tagMap. */
  tagIndex: TagIndex;
}

const AppContext = React.createContext<AppContextValue | null>(null);

export function useApp(): AppContextValue {
  const ctx = React.useContext(AppContext);
  if (!ctx) throw new Error("useApp must be used within <AppProvider>");
  return ctx;
}

export function AppProvider({ children, settings }: { children: React.ReactNode; settings: AppSettings }) {
  const [tagIndex, setTagIndex] = React.useState<TagIndex>(EMPTY_TAG_INDEX);

  // AuthGate already loaded settings. The registry is optional.
  React.useEffect(() => {
    const controller = new AbortController();
    api.getTagRegistry(controller.signal).then(
      (registry) => setTagIndex(buildTagIndex(registry)),
      () => undefined,
    );
    return () => controller.abort();
  }, []);

  const value: AppContextValue = {
    mountPoint: settings.mountpoint,
    settings,
    useClefId: settings.clef_id,
    tagIndex,
  };

  return <AppContext.Provider value={value}>{children}</AppContext.Provider>;
}
