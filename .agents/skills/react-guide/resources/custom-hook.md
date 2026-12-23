import { useState } from "react";

export function useToggle(initialState = false) {
  const [value, setValue] = useState(initialState);

  return {
    value,
    toggle: () => setValue((previous) => !previous),
    setTrue: () => setValue(true),
    setFalse: () => setValue(false),
  };
}