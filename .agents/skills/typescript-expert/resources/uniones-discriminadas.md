export type RequestState<T> =
  | { readonly status: "idle" }
  | { readonly status: "pending" }
  | { readonly status: "fulfilled"; readonly data: T }
  | { readonly status: "rejected"; readonly error: string };