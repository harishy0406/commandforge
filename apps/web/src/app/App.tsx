import React, { useState, useEffect } from 'react';
import { Sidebar, NavItem } from '../components/layout/Sidebar';
import { Header } from '../components/layout/Header';
import { CommandPalette } from '../components/layout/CommandPalette';
import { OverviewPage } from '../pages/OverviewPage';
import { CommandAssistantPage } from '../pages/CommandAssistantPage';
import { ExecutionHistoryPage } from '../pages/ExecutionHistoryPage';
import { SystemMonitorPage } from '../pages/SystemMonitorPage';
import { SettingsPage } from '../pages/SettingsPage';
import { AboutModal } from '../pages/AboutModal';
import { ApiService } from '../services/api';
import { ToastProvider } from '../hooks/useToast';

export const App: React.FC = () => {
  const [currentTab, setCurrentTab] = useState<NavItem>('overview');
  const [isSidebarCollapsed, setIsSidebarCollapsed] = useState(false);
  const [backendConnected, setBackendConnected] = useState(false);
  const [dockerAvailable, setDockerAvailable] = useState(false);
  const [aiProvider, setAiProvider] = useState('Checking...');
  const [aiModel, setAiModel] = useState('');
  const [isRefreshing, setIsRefreshing] = useState(false);
  const [selectedRecordId, setSelectedRecordId] = useState<string | null>(null);
  const [isPaletteOpen, setIsPaletteOpen] = useState(false);

  const checkHealth = async () => {
    try {
      setIsRefreshing(true);
      const health = await ApiService.getHealth();
      setBackendConnected(health.status === 'healthy');
      setDockerAvailable(Boolean(health.docker_available));
      setAiProvider(health.ai_provider || 'Mock');
      setAiModel(health.ai_model || '');
    } catch {
      setBackendConnected(false);
      setDockerAvailable(false);
      setAiProvider('Offline');
      setAiModel('');
    } finally {
      setIsRefreshing(false);
    }
  };

  useEffect(() => {
    checkHealth();
    const interval = setInterval(checkHealth, 10000);
    return () => clearInterval(interval);
  }, []);

  // Global keyboard shortcuts (Ctrl+K or Cmd+K)
  useEffect(() => {
    const handleKeyDown = (e: KeyboardEvent) => {
      if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'k') {
        e.preventDefault();
        setIsPaletteOpen((prev) => !prev);
      }
    };
    window.addEventListener('keydown', handleKeyDown);
    return () => window.removeEventListener('keydown', handleKeyDown);
  }, []);

  const handleSelectRecord = (id: string) => {
    setSelectedRecordId(id);
    setCurrentTab('history');
  };

  return (
    <ToastProvider>
      <div className="flex h-screen w-screen overflow-hidden bg-[#050811] bg-grid-pattern font-sans text-slate-100">
      {/* Sidebar Navigation */}
      <Sidebar
        currentTab={currentTab}
        onSelectTab={(tab) => {
          if (tab === 'about') {
            setCurrentTab('about');
          } else {
            setCurrentTab(tab);
          }
        }}
        isCollapsed={isSidebarCollapsed}
        onToggleCollapse={() => setIsSidebarCollapsed(!isSidebarCollapsed)}
        backendConnected={backendConnected}
        dockerAvailable={dockerAvailable}
      />

      {/* Main Content Area */}
      <div className="flex flex-1 flex-col overflow-hidden">
        <Header
          currentTab={currentTab}
          backendConnected={backendConnected}
          dockerAvailable={dockerAvailable}
          aiProvider={aiProvider}
          aiModel={aiModel}
          onRefresh={checkHealth}
          onNavigateAssistant={() => setCurrentTab('assistant')}
          onOpenPalette={() => setIsPaletteOpen(true)}
          isRefreshing={isRefreshing}
        />

        <main className="flex-1 overflow-y-auto p-6 md:p-8">
          {currentTab === 'overview' && (
            <OverviewPage
              onNavigateAssistant={() => setCurrentTab('assistant')}
              onSelectRecord={handleSelectRecord}
            />
          )}

          {currentTab === 'assistant' && <CommandAssistantPage />}

          {currentTab === 'history' && (
            <ExecutionHistoryPage
              selectedRecordId={selectedRecordId}
              onClearSelectedRecord={() => setSelectedRecordId(null)}
            />
          )}

          {currentTab === 'monitor' && <SystemMonitorPage />}

          {currentTab === 'settings' && <SettingsPage />}

          {/* About Modal */}
          {currentTab === 'about' && (
            <AboutModal onClose={() => setCurrentTab('overview')} />
          )}

          {/* Global Command Palette */}
          <CommandPalette
            isOpen={isPaletteOpen}
            onClose={() => setIsPaletteOpen(false)}
            onSelectTab={(tab) => {
              if (tab === 'about') {
                setCurrentTab('about');
              } else {
                setCurrentTab(tab);
              }
            }}
            onTriggerRefresh={checkHealth}
          />
        </main>
      </div>
    </div>
    </ToastProvider>
  );
};
