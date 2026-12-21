import * as React from "react";
import { FileMusic, Image, MousePointerClick, FileX2 } from "lucide-react";
import { PicturePreview } from "./PicturePreview";
import { SingleFileTags } from "./SingleFileTags";
import { MultiFileTags } from "./MultiFileTags";
import { HistoryToggle } from "./HistoryToggle";
import { useExplorer } from "@/context/ExplorerContext";
import { useHistoryPanel } from "@/context/HistoryContext";
import { basename } from "@/lib/utils";

function EmptyPanel({
  icon,
  title,
  subtitle,
}: {
  icon: React.ReactNode;
  title: string;
  subtitle?: string;
}) {
  return (
    <div className="flex h-full flex-col items-center justify-center gap-2 p-8 text-center text-muted-foreground">
      <div className="opacity-50">{icon}</div>
      <p className="text-sm font-medium text-foreground/80">{title}</p>
      {subtitle && <p className="max-w-[16rem] text-xs">{subtitle}</p>}
    </div>
  );
}

export function TagPanel() {
  const { selection } = useExplorer();
  const { setTarget } = useHistoryPanel();
  const [clefIdBadge, setClefIdBadge] = React.useState<React.ReactNode>(null);

  const musicFiles = React.useMemo(
    () => selection.files.filter((f) => f.type === "music"),
    [selection.files],
  );
  const selectionKey = musicFiles.map((f) => f.path).join("\n");

  // Reset the header Clef_ID badge whenever the (music) selection changes;
  // SingleFileTags re-publishes it when appropriate.
  React.useEffect(() => {
    setClefIdBadge(null);
  }, [selectionKey]);

  // The history panel only applies to a single music file. For any other
  // selection, drop the target so the panel hides (SingleFileTags owns setting
  // it when exactly one music file is selected).
  React.useEffect(() => {
    if (musicFiles.length !== 1) setTarget(null);
  }, [musicFiles, setTarget]);

  const onClefId = React.useCallback((badge: React.ReactNode) => {
    setClefIdBadge(badge);
  }, []);

  const single = selection.files.length === 1 ? selection.files[0] : undefined;
  const picture = single?.type === "picture" ? single : undefined;
  const HeaderIcon = picture ? Image : FileMusic;
  const displayedFile = picture ?? (musicFiles.length === 1 ? musicFiles[0] : undefined);
  const status = displayedFile
    ? basename(displayedFile.path)
    : musicFiles.length > 1
      ? `${musicFiles.length} music files`
      : selection.files.length
        ? `${selection.files.length} selected · no music`
        : "No file selected";

  let body: React.ReactNode;
  if (picture) {
    body = <PicturePreview key={picture.path} path={picture.path} />;
  } else if (musicFiles.length === 1) {
    body = <SingleFileTags key={musicFiles[0].path} filePath={musicFiles[0].path} onClefId={onClefId} />;
  } else if (musicFiles.length > 1) {
    body = <MultiFileTags key={selectionKey} filePaths={musicFiles.map((file) => file.path)} />;
  } else if (selection.files.length > 0) {
    body = (
      <EmptyPanel
        icon={<FileX2 className="size-10" />}
        title="No music selected"
        subtitle="The current selection contains no audio files to tag."
      />
    );
  } else {
    body = (
      <EmptyPanel
        icon={<MousePointerClick className="size-10" />}
        title="Select a track or picture"
        subtitle="Choose a track to edit its tags or a picture to preview it. Ctrl+A selects every track in the folder."
      />
    );
  }

  return (
    <aside className="flex w-[384px] shrink-0 flex-col border-l border-border bg-card/30">
      <div className="flex shrink-0 items-center justify-between gap-2 border-b border-border px-4 py-2.5">
        <div className="flex min-w-0 items-center gap-2">
          <HeaderIcon className="size-4 shrink-0 text-primary" />
          <div className="flex min-w-0 flex-col leading-tight">
            <span className="text-sm font-semibold">{picture ? "Picture preview" : "Tags"}</span>
            <span className="truncate text-xs text-muted-foreground" title={status}>
              {status}
            </span>
          </div>
        </div>
        {!picture && (
          <div className="flex shrink-0 items-center gap-2">
            {clefIdBadge}
            <HistoryToggle />
          </div>
        )}
      </div>

      <div className="min-h-0 flex-1 overflow-y-auto">{body}</div>
    </aside>
  );
}
