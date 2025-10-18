# API Specifications for Matching Engine

## Overview
This document outlines the API specifications for the cryptocurrency matching engine, detailing the endpoints for order submission and market data dissemination.

## API Endpoints

### 1. Submit Order
- **Endpoint**: `/api/v1/order`
- **Method**: `POST`
- **Description**: Submits a new order to the matching engine.
- **Request Body**:
  ```json
  {
    "order_id": "string",
    "symbol": "string",
    "side": "string", // "buy" or "sell"
    "type": "string", // "limit" or "market"
    "price": "number", // applicable for limit orders
    "quantity": "number"
  }
  ```
- **Response**:
  - **Success**: 
    ```json
    {
      "status": "success",
      "order_id": "string",
      "message": "Order submitted successfully."
    }
    ```
  - **Error**:
    ```json
    {
      "status": "error",
      "message": "Error description."
    }
    ```

### 2. Cancel Order
- **Endpoint**: `/api/v1/order/cancel`
- **Method**: `POST`
- **Description**: Cancels an existing order.
- **Request Body**:
  ```json
  {
    "order_id": "string"
  }
  ```
- **Response**:
  - **Success**: 
    ```json
    {
      "status": "success",
      "message": "Order canceled successfully."
    }
    ```
  - **Error**:
    ```json
    {
      "status": "error",
      "message": "Error description."
    }
    ```

### 3. Get Order Book
- **Endpoint**: `/api/v1/order_book`
- **Method**: `GET`
- **Description**: Retrieves the current order book for a specific trading pair.
- **Query Parameters**:
  - `symbol`: The trading pair symbol (e.g., "BTC/USD").
- **Response**:
  ```json
  {
    "symbol": "string",
    "bids": [
      {
        "price": "number",
        "quantity": "number"
      }
    ],
    "asks": [
      {
        "price": "number",
        "quantity": "number"
      }
    ]
  }
  ```

### 4. Market Data Subscription
- **Endpoint**: `/api/v1/subscribe`
- **Method**: `POST`
- **Description**: Subscribes to market data updates for a specific trading pair.
- **Request Body**:
  ```json
  {
    "symbol": "string"
  }
  ```
- **Response**:
  - **Success**: 
    ```json
    {
      "status": "success",
      "message": "Subscribed to market data."
    }
    ```
  - **Error**:
    ```json
    {
      "status": "error",
      "message": "Error description."
    }
    ```

## Error Handling
All API responses will include a `status` field indicating success or error, along with a `message` field providing additional context.

## Conclusion
This API allows for efficient order management and market data access, facilitating seamless interaction with the cryptocurrency matching engine.