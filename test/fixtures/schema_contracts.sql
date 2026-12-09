-- libws DB 契约夹具：仅可信 DDL；业务读写走 prepare。
DROP TABLE IF EXISTS libws_contract_blob;
DROP TABLE IF EXISTS libws_contract_item;

CREATE TABLE libws_contract_item (
	id INT UNSIGNED NOT NULL,
	name VARCHAR(64) NOT NULL,
	PRIMARY KEY (id)
) DEFAULT CHARSET=utf8mb4;

CREATE TABLE libws_contract_blob (
	id INT UNSIGNED NOT NULL,
	payload MEDIUMBLOB NOT NULL,
	PRIMARY KEY (id)
) DEFAULT CHARSET=utf8mb4;
