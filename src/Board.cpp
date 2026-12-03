
#include <iostream>
#include <filesystem>
#include <cmath>
#include "Board.h"

Board::Board(sf::RenderWindow& _window) : window(_window)
{
    piece_size_target = { 0, 0 };
    current_turn = 0;
}

void Board::update()
{
}

void Board::init()
{
    // Asset paths
    const std::filesystem::path dataPath = "Data";

    const auto boardPath = dataPath / "chess_board.png";
    const auto fontPath = dataPath / "Fonts" / "OpenSans-Bold.ttf";
    const auto redPath = dataPath / "red_piece.png";
    const auto blackPath = dataPath / "black_piece.png";

    // Check assets exist before loading
    auto checkFile = [](const std::filesystem::path& path)
        {
            if (!std::filesystem::exists(path))
            {
                std::cerr << "MISSING ASSET: "
                    << std::filesystem::absolute(path)
                    << std::endl;

                return false;
            }

            return true;
        };

    if (!checkFile(boardPath) ||
        !checkFile(fontPath) ||
        !checkFile(redPath) ||
        !checkFile(blackPath))
    {
        throw std::runtime_error("One or more game assets are missing.");
    }

    // Calculate board dimensions
    sf::Vector2u window_size = window.getSize();

    float tile_size = std::floor(window_size.y / 10.f);

    piece_size_target =
    {
        std::floor(tile_size * 9.f / 10.f),
        std::floor(tile_size * 9.f / 10.f)
    };

    // Create grid
    grid_size = { 8, 8 };

    grid_origin = { tile_size, tile_size };

    grid.reserve(grid_size.x * grid_size.y);

    for (int i = 0; i < grid_size.x; i++)
    {
        for (int j = 0; j < grid_size.y; j++)
        {
            grid.emplace_back(
                std::make_shared<Tile>(
                    Tile(
                        tile_size,
                        {
                            j * tile_size + grid_origin.x,
                            i * tile_size + grid_origin.y
                        },
                        { j, i }
                    )
                )
            );
        }
    }

    // Load board texture
    board_texture = std::make_unique<sf::Texture>(boardPath);

    board_sprite = std::make_unique<sf::Sprite>(*board_texture);

    board_sprite->setPosition(
        { grid_origin.x, grid_origin.y }
    );

    // Scale board sprite
    sf::Vector2f grid_pixel_size =
    {
        grid_size.x * tile_size,
        grid_size.y * tile_size
    };

    sf::Vector2f board_scale_factor =
    {
        grid_pixel_size.x / board_sprite->getGlobalBounds().size.x,
        grid_pixel_size.y / board_sprite->getGlobalBounds().size.y
    };

    board_sprite->scale(board_scale_factor);

    // Load font
    font = std::make_unique<sf::Font>(fontPath);

    // Board column numbers
    board_column_nums.reserve(grid_size.x);

    for (int i = 0; i < grid_size.x; i++)
    {
        board_column_nums.push_back(
            std::make_unique<sf::Text>(
                *font,
                std::to_string(i),
                tile_size / 3
            )
        );

        board_column_nums.back()->setOrigin(
            {
                board_column_nums.back()->getGlobalBounds().size.x / 2,
                board_column_nums.back()->getGlobalBounds().size.y
            }
        );

        board_column_nums.back()->setPosition(
            sf::Vector2f(
                grid_origin.x + (tile_size * i) + tile_size / 2,
                grid_origin.y - tile_size / 4
            )
        );
    }

    // Board row numbers
    board_row_nums.reserve(grid_size.y);

    for (int i = 0; i < grid_size.y; i++)
    {
        board_row_nums.push_back(
            std::make_unique<sf::Text>(
                *font,
                std::to_string(i),
                tile_size / 3
            )
        );

        board_row_nums.back()->setOrigin(
            {
                board_row_nums.back()->getGlobalBounds().size.x,
                board_row_nums.back()->getGlobalBounds().size.y / 2
            }
        );

        board_row_nums.back()->setPosition(
            sf::Vector2f(
                grid_origin.x - tile_size / 5,
                grid_origin.y + (tile_size * i) + tile_size / 2
            )
        );
    }

    // Load piece textures
    piece_textures.reserve(2);

    piece_textures.emplace_back(
        std::make_unique<sf::Texture>(redPath)
    );

    piece_textures.emplace_back(
        std::make_unique<sf::Texture>(blackPath)
    );

    // Piece origin
    piece_origin = { 15, 14 };

    // Create players
    players.reserve(2);

    players.emplace_back(
        std::make_unique<Player>(RED)
    );

    players.emplace_back(
        std::make_unique<Player>(BLACK)
    );

    // Add fox piece
    players[RED]->addPiece(
        std::make_shared<Piece>(
            *piece_textures[RED],
            RED,
            piece_size_target,
            piece_origin
        )
    );

    grid[3 + 7 * grid_size.x]->dropPiece(
        players[RED]->getPieces().back()
    );

    // Add hound pieces
    players[BLACK]->getPieces().reserve(4);

    for (int i = 0; i < 7; i += 2)
    {
        players[BLACK]->addPiece(
            std::make_shared<Piece>(
                *piece_textures[BLACK],
                BLACK,
                piece_size_target,
                piece_origin
            )
        );

        grid[i]->dropPiece(
            players[BLACK]->getPieces().back()
        );
    }

    // Start turn
    current_turn = 0;

    std::cout << "Board initialised successfully!\n";
}

void Board::mouseButtonPressed(
    const sf::Event::MouseButtonPressed* event)
{
    if (hover_tile != nullptr &&
        hover_tile->getPiece() != nullptr)
    {
        if (hover_tile->getPiece()->getPlayerID() == current_turn)
        {
            hover_tile->clicked(event, held_piece);
        }
    }
}

void Board::mouseButtonReleased(
    const sf::Event::MouseButtonReleased* event)
{
    if (held_piece != nullptr)
    {
        std::shared_ptr<Piece> piece = held_piece;

        held_piece = nullptr;

        if (hover_tile != nullptr)
        {
            if (!hover_tile->dropPiece(piece))
            {
                if (piece->getOrigin().x >= 0)
                {
                    grid[
                        piece->getOrigin().x +
                            grid_size.x * piece->getOrigin().y
                    ]->dropPiece(piece);
                }
                else
                {
                    players[piece->getPlayerID()]->removePiece(piece);
                }
            }
            else if (piece->getOrigin() != piece->getDestination())
            {
                std::cout << "Piece moved from ("
                    << piece->getOrigin().x << ","
                    << piece->getOrigin().y
                    << ") to ("
                    << piece->getDestination().x << ","
                    << piece->getDestination().y
                    << ")." << std::endl;

                endTurn();
            }
        }
        else
        {
            if (piece->getOrigin().x >= 0)
            {
                grid[
                    piece->getOrigin().x +
                        grid_size.x * piece->getOrigin().y
                ]->dropPiece(piece);
            }
        }
    }
}

void Board::mouseMoved(
    const sf::Event::MouseMoved* event)
{
    if (held_piece != nullptr)
    {
        held_piece->getSprite().setPosition(
            sf::Vector2f(event->position)
        );
    }

    if (board_sprite->getGlobalBounds().contains(
        sf::Vector2f(event->position)))
    {
        sf::Vector2i position;

        position.x = std::floor(
            (event->position.x - grid_origin.x) /
            grid[0]->getSize()
        );

        position.y = std::floor(
            (event->position.y - grid_origin.y) /
            grid[0]->getSize()
        );

        // Bounds check
        if (position.x < 0 || position.x >= grid_size.x ||
            position.y < 0 || position.y >= grid_size.y)
        {
            return;
        }

        if (hover_tile != grid[
            position.y * grid_size.x + position.x])
        {
            if (hover_tile != nullptr)
            {
                hover_tile->setHover(false);
            }

            hover_tile = grid[
                position.y * grid_size.x + position.x
            ];

            hover_tile->setHover(true);
        }
    }
    else
    {
        if (hover_tile != nullptr)
        {
            hover_tile->setHover(false);
        }

        hover_tile = nullptr;
    }
}

void Board::render()
{
    window.draw(*board_sprite);

    for (auto& text : board_row_nums)
    {
        window.draw(*text);
    }

    for (auto& text : board_column_nums)
    {
        window.draw(*text);
    }

    for (auto& tile : grid)
    {
        window.draw(tile->getShape());
    }

    for (auto& player : players)
    {
        for (auto& piece : player->getPieces())
        {
            if (piece != held_piece)
            {
                window.draw(piece->getSprite());
            }
        }
    }

    if (held_piece != nullptr)
    {
        window.draw(held_piece->getSprite());
    }
}

void Board::endTurn()
{
    current_turn++;

    if (current_turn >= players.size())
    {
        current_turn = 0;
    }
}
