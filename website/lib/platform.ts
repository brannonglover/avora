import { useSyncExternalStore } from "react";

// iPhone and iPad, the only phones and tablets Avora runs on. iPadOS reports
// itself as a Mac, so touch has to tell the two apart.
export function isIOS(): boolean {
  const { userAgent, maxTouchPoints } = navigator;
  return (
    /iPhone|iPad|iPod/.test(userAgent) ||
    (/Macintosh/.test(userAgent) && maxTouchPoints > 1)
  );
}

const never = () => () => {};

// False while rendering on the server, so the page starts out as the Mac one.
export function useIsIOS(): boolean {
  return useSyncExternalStore(never, isIOS, () => false);
}
