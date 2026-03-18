import {sendWithPromise} from 'chrome://resources/js/cr.js';

export interface SovereigntyLogEntry {
  ts: number;
  src: string;
  lvl: string;
  msg: string;
}

export interface SovereigntyTorState {
  enabled: boolean;
  available: boolean;
  status: string;
  socksPort: number;
  controlPort: number;
  logEntries: SovereigntyLogEntry[];
}

export interface SovereigntyIpfsState {
  dnslinkFallback: boolean;
  discoveryHttp: boolean;
  discoveryRate: number;
  logEntries: SovereigntyLogEntry[];
}

export interface SovereigntyBrowserProxy {
  getLogEntries(): Promise<SovereigntyLogEntry[]>;
  clearLog(): Promise<void>;
  getTorState(): Promise<SovereigntyTorState>;
  setTorEnabled(enabled: boolean): Promise<void>;
  getIpfsState(): Promise<SovereigntyIpfsState>;
  setIpfsDnslinkFallback(enabled: boolean): Promise<void>;
  setIpfsDiscoveryHttp(enabled: boolean): Promise<void>;
}

export class SovereigntyBrowserProxyImpl implements SovereigntyBrowserProxy {
  getLogEntries(): Promise<SovereigntyLogEntry[]> {
    return sendWithPromise('getSovereigntyLogEntries');
  }

  clearLog(): Promise<void> {
    return sendWithPromise('clearSovereigntyLog');
  }

  getTorState(): Promise<SovereigntyTorState> {
    return sendWithPromise('getSovereigntyTorState');
  }

  setTorEnabled(enabled: boolean): Promise<void> {
    return sendWithPromise('setSovereigntyTorEnabled', enabled);
  }

  getIpfsState(): Promise<SovereigntyIpfsState> {
    return sendWithPromise('getSovereigntyIpfsState');
  }

  setIpfsDnslinkFallback(enabled: boolean): Promise<void> {
    return sendWithPromise('setSovereigntyIpfsDnslinkFallback', enabled);
  }

  setIpfsDiscoveryHttp(enabled: boolean): Promise<void> {
    return sendWithPromise('setSovereigntyIpfsDiscoveryHttp', enabled);
  }

  static getInstance(): SovereigntyBrowserProxy {
    return instance || (instance = new SovereigntyBrowserProxyImpl());
  }

  static setInstance(obj: SovereigntyBrowserProxy) {
    instance = obj;
  }
}

let instance: SovereigntyBrowserProxy|null = null;
