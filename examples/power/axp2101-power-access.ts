type PowerRegisterIO = { readUint8(register: number): number; writeUint8(register: number, value: number): void }
type PowerEnvironment = { power?: { getAxp2101Power?: () => PowerRegisterIO } }
/** Reference the SDK-owned PMIC; never mutate a preloaded class prototype. */
export function getAxp2101Power(): PowerRegisterIO | undefined {
  return (globalThis as typeof globalThis & PowerEnvironment).power?.getAxp2101Power?.()
}
