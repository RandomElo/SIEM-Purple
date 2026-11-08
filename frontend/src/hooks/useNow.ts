import { useEffect, useState } from "react";

// Re-renders every second: lets a view react to wall-clock time passing
// (e.g. a live alert falling out of "en cours") without a server push.
export function useNow(): number {
  const [now, setNow] = useState(() => Date.now());
  useEffect(() => {
    const timer = setInterval(() => setNow(Date.now()), 1000);
    return () => clearInterval(timer);
  }, []);
  return now;
}
