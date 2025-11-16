-- =====================================================
-- BANCO DE DADOS: Relatório de Atendimentos (Jul-Dez)
-- =====================================================
CREATE DATABASE IF NOT EXISTS relatorio_atendimentos;
USE relatorio_atendimentos;
-- ==========================
-- 1 Tabela de Pacientes
-- ==========================
CREATE TABLE pacientes (
 id_paciente INT AUTO_INCREMENT PRIMARY KEY,
 nome VARCHAR(100),
 idade INT,
 faixa_etaria VARCHAR(20),
 surdo BOOLEAN DEFAULT FALSE,
 frequencia ENUM('Baixa', 'Média', 'Alta'),
 data_cadastro DATE
);
-- ==========================
-- 2 Tabela de Especialidades Médicas
-- ==========================
CREATE TABLE especialidades (
 id_especialidade INT AUTO_INCREMENT PRIMARY KEY,
 nome_especialidade VARCHAR(50)
);
INSERT INTO especialidades (nome_especialidade) VALUES
('Clínico Geral'),
('Pediatria'),
('Cardiologia'),
('Ortopedia'),
('Dermatologia');
-- ==========================
-- 3 Tabela de Atendimentos
-- ==========================
CREATE TABLE atendimentos (
 id_atendimento INT AUTO_INCREMENT PRIMARY KEY,
 id_paciente INT,
 id_especialidade INT,
 data_atendimento DATE,
 tipo_atendimento ENUM('Consulta', 'Exame de rotina', 'Retorno',
'Emergência', 'Vacinação'),
 surdo BOOLEAN DEFAULT FALSE,
 mes VARCHAR(10),
 ano INT,
 FOREIGN KEY (id_paciente) REFERENCES pacientes(id_paciente),
 FOREIGN KEY (id_especialidade) REFERENCES
especialidades(id_especialidade)
);
-- ==========================
-- 4 Tabela de Resumo Mensal
-- ==========================
CREATE TABLE resumo_mensal (
 id_resumo INT AUTO_INCREMENT PRIMARY KEY,
 mes VARCHAR(10),
 atendimentos_gerais INT,
 atendimentos_surdos INT,
 porcent_surdos DECIMAL(5,2)
);
INSERT INTO resumo_mensal (mes, atendimentos_gerais,
atendimentos_surdos, porcent_surdos) VALUES
('Jul', 200, 6, 3.00),
('Ago', 210, 6, 3.00),
('Set', 215, 6, 3.00),
('Out', 220, 7, 3.00),
('Nov', 225, 7, 3.00),
('Dez', 210, 6, 3.00);
-- ==========================
-- 5 Exemplos de Pacientes (dados simulados)
-- ==========================
INSERT INTO pacientes (nome, idade, faixa_etaria, surdo, frequencia,
data_cadastro) VALUES
('João Silva', 32, '26-40', FALSE, 'Média', '2025-07-02'),
('Maria Santos', 15, '13-25', TRUE, 'Baixa', '2025-08-10'),
('Pedro Oliveira', 61, '60+', FALSE, 'Alta', '2025-09-15'),
('Ana Costa', 27, '26-40', FALSE, 'Média', '2025-10-03'),
('Lucas Almeida', 10, '0-12', TRUE, 'Baixa', '2025-11-12');
-- ==========================
-- 6 Exemplos de Atendimentos (dados simulados)
-- ==========================
INSERT INTO atendimentos (id_paciente, id_especialidade,
data_atendimento, tipo_atendimento, surdo, mes, ano) VALUES
(1, 1, '2025-07-05', 'Consulta', FALSE, 'Jul', 2025),
(2, 2, '2025-07-12', 'Exame de rotina', TRUE, 'Jul', 2025),
(3, 3, '2025-09-23', 'Emergência', FALSE, 'Set', 2025),
(4, 1, '2025-10-11', 'Retorno', FALSE, 'Out', 2025),
(5, 2, '2025-11-03', 'Consulta', TRUE, 'Nov', 2025);
-- =====================================================
-- CONSULTAS EXEMPLO
-- =====================================================
-- Total de atendimentos e porcentagem de surdos
SELECT
 COUNT(*) AS total_atendimentos,
 SUM(CASE WHEN surdo = TRUE THEN 1 ELSE 0 END) AS total_surdos,
 ROUND(SUM(CASE WHEN surdo = TRUE THEN 1 ELSE 0 END) / COUNT(*) *
100, 2) AS porcent_surdos
FROM atendimentos;
-- Atendimentos por especialidade
SELECT
 e.nome_especialidade,
 COUNT(a.id_atendimento) AS total_atendimentos
FROM atendimentos a
JOIN especialidades e ON a.id_especialidade = e.id_especialidade
GROUP BY e.nome_especialidade
ORDER BY total_atendimentos DESC;
-- Evolução mensal dos atendimentos
SELECT mes, atendimentos_gerais, atendimentos_surdos, porcent_surdos
FROM resumo_mensal
ORDER BY FIELD(mes, 'Jul', 'Ago', 'Set', 'Out', 'Nov', 'Dez');