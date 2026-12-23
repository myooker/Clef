import * as React from "react";
import { ImageOff, ZoomIn } from "lucide-react";
import { Dialog, DialogContent, DialogTitle, DialogTrigger } from "@/components/ui/dialog";
import { api } from "@/lib/api";
import { basename } from "@/lib/utils";

export function PicturePreview({ path }: { path: string }) {
  const [state, setState] = React.useState<"loading" | "ready" | "failed">("loading");
  const src = api.fileUrl(path);
  const name = basename(path);

  if (state === "failed") {
    return (
      <div role="status" className="flex h-full flex-col items-center justify-center gap-2 text-sm text-muted-foreground">
        <ImageOff className="size-10 opacity-50" />
        Could not preview this picture.
      </div>
    );
  }

  return (
    <div className="flex h-full flex-col items-center justify-center gap-2 p-4">
      {state === "loading" && <span role="status" className="text-sm text-muted-foreground">Loading picture…</span>}
      <Dialog>
        <DialogTrigger asChild>
          <button
            type="button"
            disabled={state === "loading"}
            className="flex min-h-0 max-w-full cursor-zoom-in flex-col items-center gap-2 rounded-lg text-xs text-muted-foreground hover:text-foreground disabled:hidden"
            onKeyDown={(e) => {
              if (e.key === "Enter") e.stopPropagation();
            }}
          >
            <img
              src={src}
              alt={name}
              className="min-h-0 rounded-lg object-contain"
              onLoad={() => setState("ready")}
              onError={() => setState("failed")}
            />
            <span className="flex shrink-0 items-center gap-1">
              <ZoomIn className="size-4" /> Enlarge
            </span>
          </button>
        </DialogTrigger>
        <DialogContent
          aria-describedby={undefined}
          className="w-fit max-w-[95vw] grid-cols-1"
          onKeyDown={(e) => e.stopPropagation()}
        >
          <DialogTitle className="truncate pr-6" title={name}>{name}</DialogTitle>
          <img src={src} alt={name} className="mx-auto max-h-[75vh] object-contain" />
        </DialogContent>
      </Dialog>
    </div>
  );
}
