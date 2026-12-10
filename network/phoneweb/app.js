(() => {
  'use strict';

  const $ = (id) => document.getElementById(id);
  const joinPanel = $('joinPanel');
  const gamePanel = $('gamePanel');
  const joinForm = $('joinForm');
  const content = $('content');
  const feedback = $('feedback');
  const connectionDot = $('connectionDot');
  const connectionLabel = $('connectionLabel');
  const phaseLabel = $('phaseLabel');
  const timerLabel = $('timer');

  let token = sessionStorage.getItem('quizlixToken') || '';
  let playerName = sessionStorage.getItem('quizlixPlayerName') || '';
  let playerId = Number(sessionStorage.getItem('quizlixPlayerId') || '0');
  let currentPhase = '';
  let lastPlayers = [];
  let lastSequence = Number(sessionStorage.getItem('quizlixSequence') || '0');
  let currentQuestionId = null;
  let answerLocked = false;
  let voteLocked = false;
  let selectedTactic = '';
  let tacticPlayers = [];
  let pollActive = false;
  let pollTimer = null;

  function makeMessageId() {
    return 'phone-' + Date.now().toString(36) + '-' + Math.random().toString(36).slice(2, 12);
  }

  function setConnection(state, label) {
    connectionDot.className = 'dot ' + state;
    connectionLabel.textContent = label;
  }

  function api(path, options = {}) {
    const headers = Object.assign({ 'Content-Type': 'application/json' }, options.headers || {});
    if (token) headers.Authorization = 'Bearer ' + token;
    return fetch(path, Object.assign({}, options, { headers, cache: 'no-store' }));
  }

  async function readJson(response) {
    const data = await response.json().catch(() => ({}));
    if (!response.ok || data.ok === false) throw new Error(data.error || ('Błąd HTTP ' + response.status));
    return data;
  }

  function showGame() {
    joinPanel.classList.add('hidden');
    gamePanel.classList.remove('hidden');
    $('playerName').textContent = playerName || 'Gracz';
  }

  function showJoin(message = '') {
    gamePanel.classList.add('hidden');
    joinPanel.classList.remove('hidden');
    $('joinError').textContent = message;
  }

  function setPhase(name, seconds = null) {
    currentPhase = name;
    phaseLabel.textContent = name;
    timerLabel.textContent = Number.isFinite(seconds) ? (seconds + ' s') : '';
  }

  function makeButton(text, className, onClick) {
    const button = document.createElement('button');
    button.type = 'button';
    button.className = className || 'option';
    button.textContent = text;
    button.addEventListener('click', onClick);
    return button;
  }

  function renderLobby(players = []) {
    setPhase('Lobby · oczekiwanie na rozpoczęcie');
    content.replaceChildren();
    const title = document.createElement('h2');
    title.className = 'section-title';
    title.textContent = 'Jesteś w pokoju';
    const copy = document.createElement('p');
    copy.className = 'muted section-copy';
    copy.textContent = 'Poczekaj, aż host rozpocznie rozgrywkę.';
    const list = document.createElement('div');
    list.className = 'player-list';
    players.forEach((player) => {
      const item = document.createElement('div');
      item.className = 'player-item';
      const name = document.createElement('span');
      name.textContent = player.name || 'Gracz';
      const points = document.createElement('strong');
      points.textContent = (Number(player.points) || 0) + ' pkt';
      item.append(name, points);
      list.append(item);
    });
    content.append(title, copy, list);
  }

  async function sendCommand(command) {
    const response = await api('/api/command', {
      method: 'POST',
      body: JSON.stringify(Object.assign({ v: 1, messageId: makeMessageId() }, command))
    });
    return readJson(response);
  }

  function renderCategories(message) {
    voteLocked = false;
    const categories = Array.isArray(message.categories) ? message.categories : [];
    const voteSeconds = Number(message.seconds || message.durationSeconds || 20);
    setPhase('Głosowanie na kategorię', voteSeconds);
    content.replaceChildren();
    const title = document.createElement('h2');
    title.className = 'section-title';
    title.textContent = 'Wybierz kategorię';
    const copy = document.createElement('p');
    copy.className = 'muted section-copy';
    copy.textContent = 'Oddaj jeden głos. Po zatwierdzeniu nie można go zmienić.';
    const list = document.createElement('div');
    list.className = 'option-list';
    categories.forEach((category) => {
      const id = typeof category === 'string' ? category : category.id;
      const name = typeof category === 'string' ? category : (category.name || category.id);
      const button = makeButton(name, 'option', () => {
        if (voteLocked) return;
        voteLocked = true;
        list.querySelectorAll('button').forEach((item) => item.disabled = true);
        button.classList.add('selected');
        sendCommand({ type: 'category_vote', category: id })
          .then(() => feedback.textContent = 'Głos został wysłany.')
          .catch((error) => { voteLocked = false; feedback.textContent = error.message; });
      });
      list.append(button);
    });
    content.append(title, copy, list);

    if (message.counterAvailable === true || message.allowCounter === true) {
      const counter = makeButton('Użyj kontry', 'counter', async () => {
        counter.disabled = true;
        try {
          await sendCommand({ type: 'counter_used' });
          feedback.textContent = 'Żądanie kontry wysłane.';
        } catch (error) {
          counter.disabled = false;
          feedback.textContent = error.message;
        }
      });
      const row = document.createElement('div');
      row.className = 'action-row';
      row.append(counter);
      content.append(row);
    }
  }

  function renderTactics(message) {
    setPhase('Wybór zagrywki');
    selectedTactic = '';
    tacticPlayers = (Array.isArray(message.players) ? message.players : []).filter((player) => Number(player.id) !== playerId);
    const tactics = Array.isArray(message.tactics) ? message.tactics : [];
    content.replaceChildren();
    const title = document.createElement('h2');
    title.className = 'section-title';
    title.textContent = 'Wybierz zagrywkę';
    const copy = document.createElement('p');
    copy.className = 'muted section-copy';
    copy.textContent = 'Wskaż zagrywkę i przeciwnika.';
    const list = document.createElement('div');
    list.className = 'option-list';
    tactics.forEach((tactic) => {
      const id = tactic.id || tactic.tacticId;
      const button = makeButton(tactic.name || id, 'option', () => {
        selectedTactic = id;
        list.querySelectorAll('button').forEach((item) => item.classList.remove('selected'));
        button.classList.add('selected');
        showTargetButtons();
      });
      list.append(button);
    });
    content.append(title, copy, list);
    showTargetButtons();

    function showTargetButtons() {
      const old = content.querySelector('.target-row');
      if (old) old.remove();
      if (!selectedTactic) return;
      const row = document.createElement('div');
      row.className = 'option-list target-row';
      tacticPlayers.forEach((player) => {
        const button = makeButton('Wybierz: ' + (player.name || ('Gracz ' + player.id)), 'option', async () => {
          button.disabled = true;
          try {
            await sendCommand({ type: 'tactic_selected', tacticId: selectedTactic, targetPlayerId: Number(player.id) });
            feedback.textContent = 'Zagrywka została wysłana.';
            row.querySelectorAll('button').forEach((item) => item.disabled = true);
          } catch (error) {
            button.disabled = false;
            feedback.textContent = error.message;
          }
        });
        row.append(button);
      });
      content.append(row);
    }
  }

  function renderQuestion(message) {
    currentQuestionId = Number(message.id ?? message.questionId);
    answerLocked = false;
    setPhase('Pytanie · runda ' + (message.round || ''));
    content.replaceChildren();
    const title = document.createElement('h2');
    title.className = 'section-title';
    title.textContent = message.text || 'Pytanie';
    const copy = document.createElement('p');
    copy.className = 'muted section-copy';
    copy.textContent = message.categoryName || message.category || 'Wybierz poprawną odpowiedź.';
    const list = document.createElement('div');
    list.className = 'option-list';
    (Array.isArray(message.answers) ? message.answers : []).forEach((answer, index) => {
      const button = makeButton(String.fromCharCode(65 + index) + ' · ' + answer, 'option', async () => {
        if (answerLocked) return;
        answerLocked = true;
        list.querySelectorAll('button').forEach((item) => item.disabled = true);
        button.classList.add('selected');
        try {
          await sendCommand({ type: 'answer', questionId: currentQuestionId, answerId: index });
          feedback.textContent = 'Odpowiedź została wysłana.';
        } catch (error) {
          feedback.textContent = error.message;
        }
      });
      list.append(button);
    });
    content.append(title, copy, list);
  }

  function renderRanking(players, final = false) {
    setPhase(final ? 'Końcowy ranking' : 'Wyniki rundy');
    content.replaceChildren();
    const title = document.createElement('h2');
    title.className = 'section-title';
    title.textContent = final ? 'Koniec gry' : 'Aktualny ranking';
    const list = document.createElement('div');
    list.className = 'player-list';
    (Array.isArray(players) ? players : []).forEach((player, index) => {
      const item = document.createElement('div');
      item.className = 'rank-item';
      const place = document.createElement('span');
      place.className = 'place';
      place.textContent = String(index + 1).padStart(2, '0');
      const name = document.createElement('span');
      name.className = 'rank-name';
      name.textContent = player.name || 'Gracz';
      const points = document.createElement('strong');
      points.className = 'rank-points';
      points.textContent = (Number(player.points) || 0) + ' pkt';
      item.append(place, name, points);
      list.append(item);
    });
    content.append(title, list);
  }

  function processMessage(message) {
    const type = message.type;
    if (type === 'welcome') {
      if (Number.isFinite(message.playerId)) feedback.textContent = 'Dołączono do pokoju.';
    } else if (type === 'players') {
      lastPlayers = Array.isArray(message.players) ? message.players : [];
      if (!currentPhase || currentPhase.startsWith('Lobby') || currentPhase.startsWith('Oczekiwanie'))
        renderLobby(lastPlayers);
    } else if (type === 'game_started') {
      setPhase('Gra rozpoczęta');
      feedback.textContent = 'Powodzenia!';
    } else if (type === 'category_vote_request' || type === 'category_vote_started') {
      renderCategories(message);
    } else if (type === 'category_vote_result') {
      setPhase('Wybrana kategoria');
      feedback.textContent = message.categoryName || message.category || 'Głosowanie zakończone.';
    } else if (type === 'tactics_available') {
      renderTactics(message);
    } else if (type === 'question' || type === 'question_started') {
      renderQuestion(message.question && typeof message.question === 'object' ? message.question : message);
    } else if (type === 'timer') {
      timerLabel.textContent = Math.max(0, Number(message.seconds) || 0) + ' s';
    } else if (type === 'answer_result' || type === 'round_result' || type === 'question_end') {
      answerLocked = true;
      const result = message.correct === true || message.lastAnswerCorrect === true ? 'Dobra odpowiedź!' : 'Odpowiedź zapisana.';
      feedback.textContent = message.message || result;
      if (message.players) renderRanking(message.players, false);
    } else if (type === 'ranking') {
      renderRanking(message.players || [], message.final === true);
    } else if (type === 'game_finished' || type === 'game_over') {
      if (message.players) renderRanking(message.players, true);
      setPhase('Rozgrywka zakończona');
    } else if (type === 'error') {
      feedback.textContent = message.message || 'Host odrzucił komunikat.';
    }
  }

  async function pollEvents() {
    if (!pollActive || !token) return;
    try {
      playerId = Number(sessionStorage.getItem('quizlixPlayerId') || '0');
      const response = await api('/api/events?after=' + encodeURIComponent(lastSequence), { method: 'GET', headers: {} });
      const data = await readJson(response);
      setConnection('online', 'Połączono');
      for (const event of (data.events || [])) {
        if (Number(event.sequence) > lastSequence) {
          lastSequence = Number(event.sequence);
          if (event.message) processMessage(event.message);
        }
      }
      sessionStorage.setItem('quizlixSequence', String(lastSequence));
    } catch (error) {
      if (error.message.includes('Sesja telefonu wygasła')) {
        pollActive = false;
        token = '';
        sessionStorage.removeItem('quizlixToken');
        sessionStorage.removeItem('quizlixPlayerName');
        sessionStorage.removeItem('quizlixPlayerId');
        sessionStorage.removeItem('quizlixSequence');
        showJoin('Sesja wygasła. Dołącz ponownie.');
        setConnection('', 'Sesja zakończona');
        return;
      }
      setConnection('offline', 'Ponawianie połączenia');
      feedback.textContent = error.message;
    }
    if (pollActive) pollTimer = window.setTimeout(pollEvents, 500);
  }

  async function startSession() {
    showGame();
    setConnection('online', 'Połączono');
    pollActive = true;
    await pollEvents();
  }

  joinForm.addEventListener('submit', async (event) => {
    event.preventDefault();
    const nickname = $('nickname').value.trim();
    $('joinError').textContent = '';
    if (!nickname) return;
    const submit = joinForm.querySelector('button[type="submit"]');
    submit.disabled = true;
    try {
      const response = await fetch('/api/join', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ playerName: nickname }),
        cache: 'no-store'
      });
      const data = await readJson(response);
      token = data.token;
      playerName = data.playerName;
      playerId = Number(data.playerId) || 0;
      lastSequence = 0;
      sessionStorage.setItem('quizlixToken', token);
      sessionStorage.setItem('quizlixPlayerName', playerName);
      sessionStorage.setItem('quizlixPlayerId', String(playerId));
      sessionStorage.setItem('quizlixSequence', '0');
      await startSession();
    } catch (error) {
      $('joinError').textContent = error.message;
      setConnection('offline', 'Brak połączenia');
    } finally {
      submit.disabled = false;
    }
  });

  $('leaveButton').addEventListener('click', async () => {
    try { await sendCommand({ type: 'leave' }); } catch (_) { /* sesja mogła już wygasnąć */ }
    pollActive = false;
    if (pollTimer) window.clearTimeout(pollTimer);
    token = '';
    playerName = '';
    playerId = 0;
    sessionStorage.removeItem('quizlixToken');
    sessionStorage.removeItem('quizlixPlayerName');
    sessionStorage.removeItem('quizlixPlayerId');
    sessionStorage.removeItem('quizlixSequence');
    showJoin();
    setConnection('', 'Rozłączono');
  });

  async function resumeSession() {
    if (!token) {
      showJoin();
      setConnection('', 'Gotowy');
      return;
    }
    try {
      playerId = Number(sessionStorage.getItem('quizlixPlayerId') || '0');
      const response = await api('/api/events?after=' + encodeURIComponent(lastSequence), { method: 'GET', headers: {} });
      await readJson(response);
      await startSession();
    } catch (_) {
      token = '';
      sessionStorage.removeItem('quizlixToken');
      sessionStorage.removeItem('quizlixPlayerName');
      sessionStorage.removeItem('quizlixPlayerId');
      sessionStorage.removeItem('quizlixSequence');
      showJoin('Poprzednia sesja wygasła. Dołącz ponownie.');
      setConnection('', 'Gotowy');
    }
  }

  resumeSession();
})();
