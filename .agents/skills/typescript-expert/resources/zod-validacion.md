import { z } from "zod";

export const PayloadSchema = z.object({
  id: z.string().uuid(),
  amount: z.number().positive(),
  metadata: z.record(z.string(), z.string()).optional(),
});

export type Payload = z.infer<typeof PayloadSchema>;

export function parsePayload(raw: unknown): Payload {
  return PayloadSchema.parse(raw);
}