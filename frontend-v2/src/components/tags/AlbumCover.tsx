import * as React from "react";
import { Disc3, ImagePlus, ImageUp, Trash2, UploadCloud } from "lucide-react";
import { useDialogs } from "@/hooks/useDialogs";
import { api } from "@/lib/api";
import {
  ContextMenu,
  ContextMenuTrigger,
  ContextMenuContent,
  ContextMenuItem,
} from "@/components/ui/context-menu";
import { useToast } from "@/components/ui/toast";
import { cn } from "@/lib/utils";

// File selection remounts AlbumCover. Keep edited URLs across those remounts
// and notify a newly mounted view if an earlier request finishes late.
const revisions = new Map<string, number>();
const listeners = new Set<() => void>();

function subscribe(listener: () => void) {
  listeners.add(listener);
  return () => listeners.delete(listener);
}

function refreshCover(path: string) {
  const revision = Date.now();
  revisions.set(path, revision);
  listeners.forEach((listener) => listener());
  return revision;
}

export function AlbumCover({ path }: { path?: string }) {
  const { confirm } = useDialogs();
  const [busy, setBusy] = React.useState(false);
  const revision = React.useSyncExternalStore(subscribe, () =>
    path ? revisions.get(path) ?? 0 : 0,
  );
  const [failedRevision, setFailedRevision] = React.useState<number>();
  const [dragging, setDragging] = React.useState(false);
  const fileInputRef = React.useRef<HTMLInputElement>(null);
  const { toast } = useToast();

  const hasPicture = !!path && failedRevision !== revision;

  const removePicture = async () => {
    if (!path || busy) return;
    if (!(await confirm({
      title: "Delete cover art?",
      description: "This removes all embedded pictures from this file.",
      destructive: true,
      confirmLabel: "Delete",
    }))) return;

    setBusy(true);
    try {
      await api.removeAlbumCover(path);
      setFailedRevision(refreshCover(path));
      toast("Cover art removed", "success");
    } catch (error) {
      toast(error instanceof Error ? error.message : "Could not remove cover art", "error");
    } finally {
      setBusy(false);
    }
  };

  const uploadPicture = async (file: File) => {
    if (!path || busy) return;
    if (!file.type.startsWith("image/") || !file.size) {
      toast("Choose a non-empty image file", "error");
      return;
    }

    setBusy(true);
    try {
      await api.setAlbumCover(path, file);
      refreshCover(path);
      toast("Cover image sent", "info");
    } catch (error) {
      toast(error instanceof Error ? error.message : "Could not upload cover art", "error");
    } finally {
      setBusy(false);
    }
  };

  const pickFile = () => fileInputRef.current?.click();

  const onFileChosen = (e: React.ChangeEvent<HTMLInputElement>) => {
    const file = e.target.files?.[0];
    e.target.value = "";
    if (file) void uploadPicture(file);
  };

  const onDrop = (e: React.DragEvent) => {
    e.preventDefault();
    e.stopPropagation();
    setDragging(false);
    const file = e.dataTransfer.files[0];
    if (file) void uploadPicture(file);
  };

  return (
    <ContextMenu>
      <ContextMenuTrigger asChild disabled={!path || busy}>
        <div
          onContextMenu={(e) => e.stopPropagation()}
          onDragOver={(e) => {
            if (e.dataTransfer.types.includes("Files")) {
              e.preventDefault();
              setDragging(!!path && !busy);
            }
          }}
          onDragLeave={() => setDragging(false)}
          onDrop={onDrop}
          className={cn(
            "relative mx-auto aspect-square w-full max-w-[220px] overflow-hidden rounded-xl border bg-gradient-to-br from-muted/60 to-muted/20 shadow-inner transition-colors",
            dragging
              ? "border-2 border-dashed border-primary bg-primary/10"
              : "border-border",
          )}
        >
          {hasPicture ? (
            <img
              key={revision}
              src={api.albumCoverUrl(path!) + (revision ? `&v=${revision}` : "")}
              alt="Album cover"
              className="h-full w-full object-cover"
              onError={() => setFailedRevision(revision)}
              draggable={false}
            />
          ) : (
            <div className="flex h-full w-full flex-col items-center justify-center gap-1.5 text-muted-foreground">
              <Disc3 className="size-14 opacity-40" />
              <span className="text-xs opacity-70">No cover art</span>
              {path && (
                <span className="text-[10px] opacity-50">
                  Drag &amp; drop or right-click
                </span>
              )}
            </div>
          )}
          {(dragging || busy) && (
            <div role="status" className="pointer-events-none absolute inset-0 flex flex-col items-center justify-center gap-2 bg-background/90 text-xs font-medium">
              {dragging && <UploadCloud className="size-12" />}
              {busy ? "Updating cover…" : hasPicture ? "Drop to replace cover" : "Drop to add cover"}
            </div>
          )}
        </div>
      </ContextMenuTrigger>

      <ContextMenuContent>
        {hasPicture ? (
          <>
            <ContextMenuItem disabled={busy} onSelect={pickFile}>
              <ImageUp />
              Replace picture
            </ContextMenuItem>
            <ContextMenuItem
              variant="destructive"
              disabled={busy}
              onSelect={removePicture}
            >
              <Trash2 />
              Delete picture
            </ContextMenuItem>
          </>
        ) : (
          <ContextMenuItem disabled={busy} onSelect={pickFile}>
            <ImagePlus />
            Add picture
          </ContextMenuItem>
        )}
      </ContextMenuContent>

      <input
        ref={fileInputRef}
        type="file"
        accept="image/*"
        hidden
        onChange={onFileChosen}
      />
    </ContextMenu>
  );
}
