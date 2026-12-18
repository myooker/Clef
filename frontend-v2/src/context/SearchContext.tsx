import * as React from "react";
import { useLocation } from "react-router-dom";
import { api } from "@/lib/api";
import type { SearchResult } from "@/lib/types";

/** How long the query must stay still before `/api/search` is called. */
const DEBOUNCE_MS = 250;

interface SearchContextValue {
  query: string;
  setQuery: (q: string) => void;
  inputRef: React.RefObject<HTMLInputElement>;
  focusSearch: () => void;
  /** Library-wide matches for the current query from `/api/search`. */
  results: SearchResult[];
  /** True from the moment the query changes until its search request settles. */
  searching: boolean;
  /** Message from the last failed search request, or null. */
  error: string | null;
}

const SearchContext = React.createContext<SearchContextValue | null>(null);

export function useSearch(): SearchContextValue {
  const ctx = React.useContext(SearchContext);
  if (!ctx) throw new Error("useSearch must be used within <SearchProvider>");
  return ctx;
}

export function SearchProvider({ children }: { children: React.ReactNode }) {
  const { pathname } = useLocation();
  const [query, setQuery] = React.useState("");
  const [results, setResults] = React.useState<SearchResult[]>([]);
  const [searching, setSearching] = React.useState(false);
  const [error, setError] = React.useState<string | null>(null);
  const inputRef = React.useRef<HTMLInputElement>(null);

  React.useEffect(() => {
    setQuery("");
  }, [pathname]);

  // Debounced library search. Every keystroke replaces the pending timer and
  // aborts the request it supersedes, so only the query that was typed last
  // ever populates `results`.
  React.useEffect(() => {
    const q = query.trim();
    if (!q) {
      setResults([]);
      setError(null);
      setSearching(false);
      return;
    }

    setSearching(true);
    setError(null);
    const controller = new AbortController();
    const timer = window.setTimeout(() => {
      api
        .search(q, controller.signal)
        .then((res) => {
          if (controller.signal.aborted) return;
          setResults(res);
          setError(null);
        })
        .catch((err: unknown) => {
          if (controller.signal.aborted) return;
          setResults([]);
          setError(err instanceof Error ? err.message : "Search failed");
        })
        .finally(() => {
          // Only the request that was *not* superseded ends the searching state.
          if (!controller.signal.aborted) setSearching(false);
        });
    }, DEBOUNCE_MS);

    return () => {
      window.clearTimeout(timer);
      controller.abort();
    };
  }, [query]);

  const focusSearch = React.useCallback(() => {
    inputRef.current?.focus();
    inputRef.current?.select();
  }, []);

  return (
    <SearchContext.Provider
      value={{ query, setQuery, inputRef, focusSearch, results, searching, error }}
    >
      {children}
    </SearchContext.Provider>
  );
}
